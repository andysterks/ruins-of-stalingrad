using System;
using System.IO;
using System.Net;
using System.Threading;
using System.Threading.Tasks;

namespace Ruins.Setup
{
    internal static class Feed
    {
        const string Base = "https://github.com/andysterks/ruins-of-stalingrad/releases/";
        const string Latest = Base + "latest/download/" + Release.RecordName;

        internal static bool Allowed(Uri target)
        {
            return target.IsAbsoluteUri && target.Scheme == Uri.UriSchemeHttps && target.IsDefaultPort &&
                target.UserInfo.Length == 0 && (target.Host == "github.com" ||
                target.Host == "release-assets.githubusercontent.com" || target.Host == "objects.githubusercontent.com" ||
                target.Host == "github-releases.githubusercontent.com");
        }

        static T Read<T>(string url, bool small, CancellationToken token, Func<Stream,T> read)
        {
            Uri uri = new Uri(url);
            for (int count = 0; count < 6; count++)
            {
                token.ThrowIfCancellationRequested();
                Release.Demand(Allowed(uri), "Unrecognized release host.");
                var request = (HttpWebRequest)WebRequest.Create(uri);
                request.AllowAutoRedirect = false;
                request.UseDefaultCredentials = false;
                request.Timeout = small ? 6000 : 20000;
                request.ReadWriteTimeout = request.Timeout;
                request.UserAgent = "RuinsOfStalingrad-Windows/1.0";
                request.Headers[HttpRequestHeader.CacheControl] = "no-cache";
                using (token.Register(request.Abort))
                using (var response = (HttpWebResponse)request.GetResponse())
                {
                    int code = (int)response.StatusCode;
                    if (code >= 300 && code < 400)
                    {
                        string location = response.Headers[HttpResponseHeader.Location];
                        Release.Demand(!String.IsNullOrWhiteSpace(location), "Incomplete redirect.");
                        uri = new Uri(uri, location);
                        continue;
                    }
                    Release.Demand(code == 200, "Download failed.");
                    using (var stream = response.GetResponseStream()) return read(stream);
                }
            }
            throw new InvalidDataException("Too many redirects.");
        }

        internal static Release Fetch(CancellationToken token)
        {
            return new Release(Read(Latest, true, token, Release.Text), Installation.PublicKey);
        }

        // Bound time to the main menu, even when DNS or proxy discovery stalls.
        internal static Release Probe(Func<CancellationToken,Release> fetch, int milliseconds)
        {
            using (var source = new CancellationTokenSource())
            {
                var task = Task.Run(() => fetch(source.Token));
                try
                {
                    if (task.Wait(milliseconds)) return task.Result;
                    source.Cancel();
                }
                catch (AggregateException) { /* Offline play is available. */ }
                return null;
            }
        }

        internal static void Transfer(Stream input, Stream output, long size, Action<int> progress, CancellationToken token)
        {
            byte[] buf = new byte[131072];
            long received = 0;
            int count, last = -1;
            while ((count = input.Read(buf, 0, buf.Length)) > 0)
            {
                token.ThrowIfCancellationRequested();
                received += count;
                Release.Demand(received <= size, "Download exceeded the signed size.");
                output.Write(buf, 0, count);
                int percent = (int)(received * 100 / size);
                if (percent > last) progress(last = percent);
            }
            Release.Demand(received == size, "Incomplete update.");
        }

        internal static Disk.Slot Download(Disk.Slot current, Release newer, Action<int> report, CancellationToken token)
        {
            string path = Disk.Child(Integration.Root, "download-" + Disk.NewName() + ".tmp");
            string url = Base + "download/v" + newer.Version + "/" + Release.ZipName;
            try
            {
                using (var output = new FileStream(path, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                    Read(url, false, token, delegate(Stream input)
                    {
                        Transfer(input, output, newer.Bytes, report, token);
                        return true;
                    });
                token.ThrowIfCancellationRequested();
                return Installation.Update(current, newer, path, token);
            }
            finally { Disk.BestEffort(delegate { File.Delete(path); }); }
        }
    }
}

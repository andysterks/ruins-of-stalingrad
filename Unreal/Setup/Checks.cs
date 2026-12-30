using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Threading;

namespace Ruins.Setup
{
    // All packages in this test use a throwaway key and text-only fixtures.
    // Real downloads, the publishing key and the player's installation are never accessed.
    internal static class Checks
    {
        static int checks;
        static void Test(bool condition, string message)
        {
            if (!condition) throw new Exception(message);
            Console.WriteLine("PASS " + message);
            checks++;
        }

        static void Reject<T>(Action job, string message) where T:Exception
        {
            try { job(); }
            catch (T) { Test(true, message); return; }
            throw new Exception("Expected rejection: " + message);
        }

        static string Body(string archive, string game, string guide, string version)
        {
            using (var zip = ZipFile.Open(archive, ZipArchiveMode.Create))
            {
                foreach (var name in Release.Required)
                {
                    string path = Disk.Child(game, name);
                    Directory.CreateDirectory(Path.GetDirectoryName(path));
                    File.WriteAllText(path, version + " / test / " + name);
                    zip.CreateEntryFromFile(path, Release.Prefix + name);
                }
                zip.CreateEntryFromFile(guide, Release.Prefix + "START HERE.txt");
            }
            File.WriteAllText(archive + ".sha256", Release.HashFile(archive) + "  " + Release.ZipName);
            return Publisher.Inventory(archive, version, game, guide);
        }

        static byte[] Buff(string text) { return Encoding.ASCII.GetBytes(text); }

        static void Transport()
        {
            Test(Feed.Allowed(new Uri("https://github.com/andysterks/ruins-of-stalingrad/releases/latest/")) &&
                 Feed.Allowed(new Uri("https://release-assets.githubusercontent.com/asset")), "Allow the official release servers");
            foreach (var url in new[] { "http://github.com/", "https://github.com.example.org/", "https://example.org/",
                "https://untrusted@github.com/", "https://github.com:4430/", "file:///C:/sample" })
                Test(!Feed.Allowed(new Uri(url)), "Refuse " + url);
            using (var output = new MemoryStream())
            {
                int percent = -1;
                Action<int> report = value => percent = value;
                var token = CancellationToken.None;
                Feed.Transfer(new MemoryStream(Buff("hello")), output, 5, report, token);
                Test(output.Length == 5 && percent == 100, "Stream the signed byte count");
                Reject<InvalidDataException>(() => Feed.Transfer(new MemoryStream(Buff("hello")), output, 4, report, token),
                    "Refuse an oversized response");
                Reject<InvalidDataException>(() => Feed.Transfer(new MemoryStream(Buff("hi")), output, 4, report, token),
                    "Refuse an interrupted response");
                Reject<OperationCanceledException>(() => Feed.Transfer(new MemoryStream(Buff("hi")), output, 2, report,
                    new CancellationToken(true)), "Cancel a download");
            }
            Test(Feed.Probe(t => {throw new WebException();}, 500) == null, "Offline check falls back to local play");
            var clock = Stopwatch.StartNew();
            var result = Feed.Probe(t => { t.WaitHandle.WaitOne(3000); return null; }, 35);
            Test(result == null && clock.ElapsedMilliseconds < 1500, "A stalled update check cannot hold up gameplay");
        }

        static void Packages(string root, RSACryptoServiceProvider rsa)
        {
            string game = Disk.Child(root, "stage"), a = Disk.Child(root, "first.zip"), b = Disk.Child(root, "second.zip");
            string guide = Disk.Child(root, "guide.txt");
            File.WriteAllText(guide, "Fixture guide");
            string oldBody = Body(a, game, guide, "0.2.9"), newBody = Body(b, game, guide, "0.3.0");
            string key = rsa.ToXmlString(false);
            string signed = Publisher.Sign(newBody, rsa);
            var old = new Release(Publisher.Sign(oldBody, rsa), key);
            var next = new Release(signed, key);
            Test(next.Files.Count == Release.Required.Length && next.Version > old.Version, "Read a signed package");
            Release.CheckVersion(next, next);
            Test(true, "Permit repairing the same version");
            Reject<InvalidDataException>(() => new Release(signed.Replace("0.3.0", "1.3.0"), key), "Refuse a forged version");
            Reject<InvalidDataException>(() => new Release(signed.TrimEnd(), key), "Refuse a truncated release");
            Reject<InvalidDataException>(() => Release.CheckVersion(next, old), "Refuse a downgrade");
            Reject<InvalidDataException>(() => Release.CheckVersion(next,
                new Release(Publisher.Sign(oldBody.Replace("0.2.9", "0.3.0"), rsa), key)), "Refuse a reused version");
            Reject<InvalidDataException>(() => Release.Text(new MemoryStream(new byte[Release.MaxRecord + 1])),
                "Bound manifest size");
            Reject<InvalidDataException>(() => Disk.Child(root, "../wrong"), "Reject a directory escape");
            foreach (string path in new[] { "Engine/../out", "Engine//x", "Engine/CON", "Engine/LpT1.txt",
                @"Engine/path\test", "Engine/C:escape", "Engine/dir./file", "RuinsLauncher.exe", "/file" })
                Reject<InvalidDataException>(() => Release.CheckName(path), "Reject filename " + path);
            string repeated = newBody + newBody.Split('\n')[4] + "\n";
            Reject<InvalidDataException>(() => new Release(Publisher.Sign(repeated, rsa), key), "Reject a duplicate path");
            string missing = newBody.Replace("NOTICES.txt", "Engine/extra");
            Reject<InvalidDataException>(() => new Release(Publisher.Sign(missing, rsa), key), "Reject a missing runtime file");
            Reject<InvalidDataException>(() => Publisher.Inventory(a, "0.3.0", game, guide), "Publisher rejects a mismatched build");

            var first = new Disk.Slot(root, "g" + Disk.NewName(), old, true, false);
            var token = CancellationToken.None;
            first.Stage(a, token);
            first.Activate(root);
            first.Verify(true);
            var current = Disk.Slot.Open(root, key);
            Test(current.Name == first.Name && File.Exists(current.Exe), "Install in a Windows path with spaces");
            Action<Disk.Slot> publish = slot => slot.Activate(root);
            Reject<InvalidDataException>(() => current.Upgrade(next, a, token, publish), "Refuse the wrong archive");
            var corrupt = new Release(Publisher.Sign(newBody.Replace(next.Files[Release.Shipping].Hash,
                new string('B',64)), rsa), key);
            Reject<InvalidDataException>(() => current.Upgrade(corrupt, b, token, publish), "Recheck the unpacked files");
            Reject<OperationCanceledException>(() => current.Upgrade(next, b, new CancellationToken(true), publish),
                "Cancel while staging");
            Reject<IOException>(() => current.Upgrade(next, b, token, slot => {throw new IOException();}),
                "Recover from a failed registration");
            Test(Disk.Slot.Open(root, key).Name == current.Name && Directory.GetDirectories(root, "g*").Length == 1,
                "All failed updates retain only the previous version");
            current.Verify(true);
            var installed = current.Upgrade(next, b, token, publish);
            installed.Verify(true);
            Test(Disk.Slot.Open(root, key).Package.Version == next.Version && installed.Automatic && !installed.Desktop,
                "Commit an upgrade and retain preferences");
            Test(!Directory.Exists(first.Folder), "Retire replaced runtime files");
            string extra = Disk.Child(installed.Folder, "personal.txt");
            File.WriteAllText(extra, "Keep me.");
            File.WriteAllText(installed.Exe, "User edit.");
            Reject<InvalidDataException>(() => installed.Verify(true), "Detect changed installed files");
            installed.Retire(false);
            Test(File.ReadAllText(extra) == "Keep me." && File.ReadAllText(installed.Exe) == "User edit.",
                "Preserve unrecognized and edited files");
            File.Delete(extra);
            File.Delete(installed.Exe);
            Disk.Empty(installed.Folder);
            File.Delete(Disk.Child(root, "current"));
            foreach (string f in new[] { a, b, a + ".sha256", b + ".sha256", guide }) File.Delete(f);
            foreach (var name in Release.Required)
            {
                string path = Disk.Child(game, name);
                File.Delete(path);
                for (string dir = Path.GetDirectoryName(path); dir != root; dir = Path.GetDirectoryName(dir)) Disk.Empty(dir);
            }
        }

        static int Main(string[] args)
        {
            try
            {
                string root = Disk.Child(args[0], "Test install " + Disk.NewName());
                Directory.CreateDirectory(root);
                Transport();
                using (var rsa = new RSACryptoServiceProvider(3072, new CspParameters(24)))
                {
                    rsa.PersistKeyInCsp = false;
                    Packages(root, rsa);
                }
                Directory.Delete(root, false);
                Console.WriteLine("Passed {0} setup checks.", checks);
                return 0;
            }
            catch (Exception error)
            {
                Console.Error.WriteLine(error);
                return 1;
            }
        }
    }
}

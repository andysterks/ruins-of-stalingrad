using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace Ruins.Setup
{
    // The only remote input trusted by the launcher is a package described
    // by a release signed with the public key compiled into this application.
    internal sealed class Release
    {
        internal const string Header = "RuinsOfStalingrad/Windows/1";
        internal const string Prefix = "Ruins of Stalingrad/";
        internal const string ZipName = "Ruins-of-Stalingrad-Windows.zip";
        internal const string RecordName = "Ruins-of-Stalingrad-Windows.release";
        internal const int MaxRecord = 512 * 1024;
        internal const string Game = "RuinsOfStalingrad.exe";
        internal const string Shipping = "RuinsOfStalingrad/Binaries/Win64/RuinsOfStalingrad-Win64-Shipping.exe";
        internal const string Paks = "RuinsOfStalingrad/Content/Paks/";
        internal static readonly string[] Required = {
            Game, Shipping, "NOTICES.txt", Paks + "RuinsOfStalingrad-Windows.pak",
            Paks + "RuinsOfStalingrad-Windows.ucas", Paks + "RuinsOfStalingrad-Windows.utoc"
        };
        internal readonly Version Version;
        internal readonly long Bytes;
        internal readonly string Digest, Record;
        internal readonly long InstalledBytes;

        internal sealed class Entry
        {
            internal string File, Hash;
            internal long Length;
        }
        internal readonly Dictionary<string,Entry> Files =
            new Dictionary<string,Entry>(StringComparer.OrdinalIgnoreCase);

        internal static string Resource(string name)
        {
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
            using (var reader = new StreamReader(s, Encoding.ASCII))
                return reader.ReadToEnd();
        }

        internal static string Text(Stream stream)
        {
            byte[] bytes = new byte[MaxRecord + 1];
            int n = 0, count;
            while (n < bytes.Length && (count = stream.Read(bytes, n, bytes.Length - n)) != 0) n += count;
            Demand(n > 0 && n <= MaxRecord, "Unexpected release size.");
            for (int i = 0; i < n; ++i)
                Demand(bytes[i] == 10 || (bytes[i] >= 32 && bytes[i] < 127), "Invalid release text.");
            return Encoding.ASCII.GetString(bytes, 0, n);
        }

        internal static string TextFile(string path)
        {
            using (var f = File.OpenRead(path)) return Text(f);
        }

        internal static void Demand(bool ok, string message)
        {
            if (!ok) throw new InvalidDataException(message);
        }

        internal static string Hash(Stream src)
        {
            using (var hash = new SHA256CryptoServiceProvider())
                return BitConverter.ToString(hash.ComputeHash(src)).Replace("-", "");
        }
        internal static string HashFile(string file)
        {
            using (var f = File.OpenRead(file)) return Hash(f);
        }
        internal static bool IsHash(string text) { return Regex.IsMatch(text, @"\A[A-F0-9]{64}\z"); }

        static readonly Regex Piece = new Regex(@"\A[A-Za-z0-9_][A-Za-z0-9._-]*\z");
        static readonly Regex Device = new Regex(@"\A(CON|AUX|NUL|PRN|COM[0-9]|LPT[0-9])(\.|\z)",
            RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);

        internal static void CheckName(string path)
        {
            Demand(path.Length <= 180 && (path == Game || path == "NOTICES.txt" || path == Shipping ||
                path.StartsWith("Engine/", StringComparison.Ordinal) ||
                path.StartsWith("RuinsOfStalingrad/Binaries/Win64/", StringComparison.Ordinal) ||
                path.StartsWith(Paks, StringComparison.Ordinal)), "Unknown runtime file.");
            foreach (string part in path.Split('/'))
                Demand(Piece.IsMatch(part) && !part.EndsWith(".", StringComparison.Ordinal) && !Device.IsMatch(part),
                    "Invalid runtime path.");
        }

        internal static void CheckVersion(Release active, Release next)
        {
            Release.Demand(next.Version > active.Version ||
                (next.Version == active.Version && next.Digest == active.Digest),
                "This installer is older than your game or is for a different build. Download the latest setup.");
        }

        static long Size(string text)
        {
            long n = 0;
            Demand(text.Length <= 10 && long.TryParse(text, NumberStyles.None, CultureInfo.InvariantCulture, out n),
                "Invalid file size.");
            return n;
        }

        internal Release(string record, string publicKey)
        {
            Demand(record.Length <= MaxRecord && record.Length > 512 && record.EndsWith("\n", StringComparison.Ordinal),
                "Release was cut short.");
            int split = record.LastIndexOf('\n', record.Length - 2) + 1;
            string signature = record.Substring(split, record.Length - split - 1);
            string signed = record.Substring(0, split);
            Demand(Regex.IsMatch(signature, @"\A[A-Za-z0-9+/]{512}\z"), "Invalid signature size.");
            using (var rsa = new RSACryptoServiceProvider(new CspParameters(24)))
            {
                rsa.PersistKeyInCsp = false;
                rsa.FromXmlString(publicKey);
                Demand(rsa.KeySize == 3072 && rsa.VerifyData(Encoding.ASCII.GetBytes(signed),
                    CryptoConfig.MapNameToOID("SHA256"), Convert.FromBase64String(signature)),
                    "The game update could not be authenticated.");
            }
            string[] lines = signed.Split('\n');
            Demand(lines.Length >= 6 && lines.Length <= 4101 && lines[0] == Header &&
                Regex.IsMatch(lines[1], @"\A[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}\z"), "Unknown Windows release.");
            Version = System.Version.Parse(lines[1]);
            Bytes = Size(lines[2]);
            Digest = lines[3];
            Demand(Version.ToString() == lines[1] && Bytes > 0 && Bytes <= (2L << 30) && IsHash(Digest),
                "Invalid package details.");
            for (int i = 4; i < lines.Length - 1; ++i)
            {
                string[] item = lines[i].Split('|');
                Demand(item.Length == 3 && IsHash(item[2]), "Invalid file record.");
                CheckName(item[0]);
                long length = Size(item[1]);
                InstalledBytes += length;
                Demand(InstalledBytes <= (4L << 30) && !Files.ContainsKey(item[0]), "Unexpected package contents.");
                Files.Add(item[0], new Entry { File = item[0], Length = length, Hash = item[2] });
            }
            foreach (string name in Required)
                Demand(Files.ContainsKey(name) && Files[name].Length > 0, "The game package is incomplete.");
            Record = record;
        }

        // The archive remains open from the digest check through extraction.
        // A package can only target a new directory and the signed inventory.
        internal void Expand(string zipPath, string folder, CancellationToken token)
        {
            using (var stream = new FileStream(zipPath, FileMode.Open, FileAccess.Read, FileShare.Read))
            {
                Demand(stream.Length == Bytes && Hash(stream) == Digest, "The download is damaged. Try downloading it again.");
                stream.Position = 0;
                using (var zip = new ZipArchive(stream, ZipArchiveMode.Read))
                {
                    Demand(zip.Entries.Count == Files.Count + 1, "Unexpected archive layout.");
                    var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                    byte[] buffer = new byte[131072];
                    foreach (var entry in zip.Entries)
                    {
                        token.ThrowIfCancellationRequested();
                        var key = entry.FullName;
                        Demand(key.StartsWith(Prefix, StringComparison.Ordinal) && seen.Add(key) &&
                            (entry.ExternalAttributes & 0xf0000000) != 0xa0000000 &&
                            (entry.ExternalAttributes & (int)FileAttributes.ReparsePoint) == 0, "Unexpected archive entry.");
                        string name = key.Substring(Prefix.Length);
                        if (name == "START HERE.txt") continue; // Instructions for the portable download only.
                        Entry item;
                        if (!Files.TryGetValue(name, out item) || item.File != name || item.Length != entry.Length)
                            throw new InvalidDataException("Unexpected file in this update.");
                        string dest = Disk.Child(folder, name);
                        Disk.CheckTree(folder, dest);
                        Directory.CreateDirectory(Path.GetDirectoryName(dest));
                        Disk.CheckTree(folder, dest);
                        using (var input = entry.Open())
                        using (var output = new FileStream(dest, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                        {
                            long remaining = item.Length;
                            int n;
                            while ((n = input.Read(buffer, 0, buffer.Length)) > 0)
                            {
                                token.ThrowIfCancellationRequested();
                                remaining -= n;
                                Demand(remaining >= 0, "Unexpected file length.");
                                output.Write(buffer, 0, n);
                            }
                            Demand(remaining == 0, "Incomplete file.");
                        }
                        Demand(HashFile(dest) == item.Hash, "A game file did not pass verification.");
                    }
                    Demand(seen.Contains(Prefix + "START HERE.txt"), "Missing portable guide.");
                }
            }
        }
    }
}

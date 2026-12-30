using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Security.Cryptography;
using System.Text;

namespace Ruins.Setup
{
    // Developer tool only. Never add to the user setup or the game archive.
    internal static class Publisher
    {
        static readonly string Private = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "RuinsOfStalingrad-Publishing", "WindowsUpdate.dpapi");

        static void Initialise(string publicPath)
        {
            Release.Demand(!File.Exists(publicPath) && !File.Exists(Private),
                "A signing key already exists. InitKey is for the first release only.");
            using (var rsa = new RSACryptoServiceProvider(3072, new CspParameters(24)))
            {
                rsa.PersistKeyInCsp = false;
                byte[] blob = rsa.ExportCspBlob(true);
                try
                {
                    byte[] wrapped = ProtectedData.Protect(blob, null, DataProtectionScope.CurrentUser);
                    Directory.CreateDirectory(Path.GetDirectoryName(Private));
                    using (var output = new FileStream(Private, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                        output.Write(wrapped, 0, wrapped.Length);
                    Disk.WriteNew(publicPath, rsa.ToXmlString(false) + "\n");
                }
                finally { Array.Clear(blob, 0, blob.Length); }
            }
        }

        internal static string Sign(string body, RSACryptoServiceProvider rsa)
        {
            byte[] sig = rsa.SignData(Encoding.ASCII.GetBytes(body), CryptoConfig.MapNameToOID("SHA256"));
            return body + Convert.ToBase64String(sig) + "\n";
        }

        // Build the inventory from an exact match of the verified desktop
        // archive, down to each byte. Never sign a download on its own.
        internal static string Inventory(string archive, string version, string build, string guide)
        {
            var entries = new SortedDictionary<string,string>(StringComparer.Ordinal);
            bool instructions = false;
            using (var stream = File.OpenRead(archive))
            {
                string hash = Release.Hash(stream);
                string sidecar = File.ReadAllText(archive + ".sha256").Trim();
                Release.Demand(sidecar.Equals(hash + "  " + Release.ZipName, StringComparison.OrdinalIgnoreCase),
                    "The portable archive does not match the published checksum.");
                stream.Position = 0;
                using (var zip = new ZipArchive(stream, ZipArchiveMode.Read, true))
                {
                    foreach (var item in zip.Entries)
                    {
                        Release.Demand(item.FullName.StartsWith(Release.Prefix, StringComparison.Ordinal), "Bad ZIP root.");
                        string name = item.FullName.Substring(Release.Prefix.Length);
                        if (name == "START HERE.txt")
                        {
                            using (var reader = new StreamReader(item.Open()))
                                Release.Demand(!instructions && reader.ReadToEnd().Trim().Replace("\r", "") ==
                                    File.ReadAllText(guide).Replace("{VERSION}", version).Trim().Replace("\r", ""),
                                    "The portable play guide does not match this release.");
                            instructions = true;
                            continue;
                        }
                        Release.CheckName(name);
                        string source = Disk.Child(build, name);
                        Disk.CheckTree(build, source);
                        string digest;
                        using (var src = item.Open()) digest = Release.Hash(src);
                        Release.Demand(digest == Release.HashFile(source), "Packaged file mismatch at " + name);
                        entries.Add(name, name + "|" + item.Length.ToString(CultureInfo.InvariantCulture) + "|" + digest);
                    }
                }
                Release.Demand(instructions, "Missing play guide.");
                return Release.Header + "\n" + version + "\n" + stream.Length.ToString(CultureInfo.InvariantCulture) +
                    "\n" + hash + "\n" + String.Join("\n", entries.Values) + "\n";
            }
        }

        static int Main(string[] args)
        {
            try
            {
                if (args.Length == 2 && args[0] == "init")
                {
                    Initialise(args[1]);
                    Console.WriteLine("Created the public update key and its local, Windows-protected signing key.");
                    return 0;
                }
                Release.Demand(args.Length == 6, "Run Setup/Build.ps1.");
                string archive = args[0], version = args[1], build = args[2], guide = args[3];
                string publicKey = File.ReadAllText(args[4]).Trim();
                string body = Inventory(archive, version, build, guide);
                string record;
                if (File.Exists(args[5]))
                {
                    record = Release.TextFile(args[5]);
                    Release.Demand(record.StartsWith(body, StringComparison.Ordinal),
                        "A different release is staged. Move its .release file aside before signing a new version.");
                }
                else
                {
                    using (var rsa = new RSACryptoServiceProvider(new CspParameters(24)))
                    {
                        rsa.PersistKeyInCsp = false;
                        byte[] decoded = ProtectedData.Unprotect(File.ReadAllBytes(Private), null, DataProtectionScope.CurrentUser);
                        try { rsa.ImportCspBlob(decoded); }
                        finally { Array.Clear(decoded, 0, decoded.Length); }
                        Release.Demand(rsa.ToXmlString(false) == publicKey, "Wrong release key.");
                        record = Sign(body, rsa);
                    }
                }
                var release = new Release(record, publicKey);
                if (!File.Exists(args[5])) Disk.WriteNew(args[5], record);
                Console.WriteLine("Verified {0} game files, {1} bytes, Windows {2}.", release.Files.Count,
                    release.InstalledBytes, release.Version);
                return 0;
            }
            catch (Exception error)
            {
                Console.Error.WriteLine(error.Message);
                return 1;
            }
        }
    }
}

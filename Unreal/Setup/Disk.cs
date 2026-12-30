using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

namespace Ruins.Setup
{
    internal static class Disk
    {
        internal static readonly StringComparison IgnoreCase = StringComparison.OrdinalIgnoreCase;
        internal static string Child(string folder, string name)
        {
            string parent = Path.GetFullPath(folder).TrimEnd('\\') + "\\";
            string result = Path.GetFullPath(Path.Combine(parent, name));
            Release.Demand(result.StartsWith(parent, IgnoreCase) && result.Length > parent.Length,
                "A file was outside the game directory.");
            return result;
        }

        // The root is per-user. Never cross a junction, including during cleanup.
        internal static void CheckTree(string root, string file)
        {
            string path = Path.GetFullPath(file);
            string top = Path.GetFullPath(root).TrimEnd('\\');
            Release.Demand(path.Equals(top, IgnoreCase) || path.StartsWith(top + "\\", IgnoreCase), "Invalid target.");
            for (;;)
            {
                try
                {
                    if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0)
                        throw new IOException("A link was found inside the game directory.");
                }
                catch (FileNotFoundException) {}
                catch (DirectoryNotFoundException) {}
                if (path.Equals(top, IgnoreCase)) break;
                path = Path.GetDirectoryName(path);
            }
        }

        internal static void WriteNew(string file, string text)
        {
            using (var output = new FileStream(file, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                byte[] bytes = Encoding.ASCII.GetBytes(text);
                output.Write(bytes, 0, bytes.Length);
                output.Flush(true);
            }
        }

        internal static void BestEffort(Action action)
        {
            try { action(); }
            catch (IOException) {}
            catch (UnauthorizedAccessException) {}
        }

        internal static void Empty(string folder)
        {
            BestEffort(delegate
            {
                CheckTree(folder, folder);
                if (Directory.Exists(folder)) Directory.Delete(folder, false);
            });
        }

        internal static string NewName() { return Guid.NewGuid().ToString("N"); }

        // Each committed build occupies one uniquely named directory. The only
        // change that makes a build live is replacing the small current file.
        internal sealed class Slot
        {
            internal const string Manifest = "installed.release";
            internal readonly string Folder, Name;
            internal readonly Release Package;
            internal readonly bool Automatic, Desktop;
            internal string Exe { get { return Child(Folder, Release.Game); } }

            internal Slot(string root, string name, Release package, bool auto, bool desktop)
            {
                Release.Demand(Regex.IsMatch(name, @"\Ag[0-9a-f]{32}\z"), "Invalid installation directory.");
                Name = name;
                Package = package;
                Folder = Child(root, name);
                Automatic = auto;
                Desktop = desktop;
                CheckTree(root, Child(Folder, Manifest));
            }

            internal static Slot Open(string root, string publicKey)
            {
                string file = Child(root, "current");
                CheckTree(root, file);
                if (!File.Exists(file)) return null;
                string[] lines = Release.TextFile(file).Split('\n');
                Release.Demand(lines.Length == 5 && lines[0] == Release.Header &&
                    Regex.IsMatch(lines[1], @"\Ag[0-9a-f]{32}\z") && (lines[2] == "auto" || lines[2] == "manual") &&
                    (lines[3] == "desktop" || lines[3] == "start") && lines[4] == "", "Unknown installation.");
                string manifest = Child(Child(root, lines[1]), Manifest);
                CheckTree(root, manifest);
                return new Slot(root, lines[1], new Release(Release.TextFile(manifest), publicKey),
                    lines[2] == "auto", lines[3] == "desktop");
            }

            internal Slot Upgrade(Release newer, string archive, CancellationToken token, Action<Slot> publish)
            {
                Release.CheckVersion(Package, newer);
                var next = new Slot(Path.GetDirectoryName(Folder), "g" + NewName(), newer, Automatic, Desktop);
                next.Stage(archive, token);
                try
                {
                    token.ThrowIfCancellationRequested();
                    publish(next);
                }
                catch
                {
                    next.Retire(false);
                    throw;
                }
                Retire(false);
                return next;
            }

            internal void Stage(string archive, CancellationToken token)
            {
                Release.Demand(!Directory.Exists(Folder) && !File.Exists(Folder), "Setup needs a new folder.");
                Directory.CreateDirectory(Folder);
                try
                {
                    Package.Expand(archive, Folder, token);
                    WriteNew(Child(Folder, Manifest), Package.Record);
                    token.ThrowIfCancellationRequested();
                }
                catch
                {
                    Retire(true);
                    throw;
                }
            }

            internal void Activate(string root)
            {
                string dest = Child(root, "current");
                string temp = Child(root, "current-" + NewName());
                string text = String.Join("\n", Release.Header, Name, Automatic ? "auto" : "manual",
                    Desktop ? "desktop" : "start", "");
                CheckTree(root, dest);
                try
                {
                    WriteNew(temp, text);
                    if (File.Exists(dest)) File.Replace(temp, dest, null);
                    else File.Move(temp, dest);
                }
                finally { BestEffort(delegate { File.Delete(temp); }); }
            }

            internal void Verify(bool full)
            {
                foreach (var item in Package.Files.Values)
                {
                    string path = Child(Folder, item.File);
                    CheckTree(Folder, path);
                    bool executable = item.File.EndsWith(".exe", IgnoreCase) || item.File.EndsWith(".dll", IgnoreCase);
                    Release.Demand(new FileInfo(path).Length == item.Length &&
                        (!(full || executable) || Release.HashFile(path) == item.Hash), "Run setup again to repair " + item.File);
                }
            }

            // No recursive delete. Only clean our signed list. Preserve added
            // and edited files and never touch Unreal's per-user Saved folder.
            internal void Retire(bool incomplete)
            {
                var dirs = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                foreach (var item in Package.Files.Values)
                {
                    string path = Child(Folder, item.File);
                    BestEffort(delegate
                    {
                        CheckTree(Folder, path);
                        if (File.Exists(path) && (incomplete || (new FileInfo(path).Length == item.Length &&
                            Release.HashFile(path) == item.Hash))) File.Delete(path);
                    });
                    for (string d = Path.GetDirectoryName(path); !d.Equals(Folder, IgnoreCase); d = Path.GetDirectoryName(d))
                        dirs.Add(d);
                }
                string manifest = Child(Folder, Manifest);
                BestEffort(delegate
                {
                    CheckTree(Folder, manifest);
                    if (File.Exists(manifest) && (incomplete || Release.TextFile(manifest) == Package.Record))
                        File.Delete(manifest);
                });
                var ordered = new List<string>(dirs);
                ordered.Sort((a,b) => b.Length.CompareTo(a.Length));
                foreach (string d in ordered)
                    BestEffort(delegate { CheckTree(Folder, d); Empty(d); });
                Empty(Folder);
            }
        }
    }
}

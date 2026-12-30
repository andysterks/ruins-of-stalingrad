using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Threading;

namespace Ruins.Setup
{
    internal sealed class BusyException : Exception
    {
        internal BusyException() : base("Close Ruins of Stalingrad and try again.") {}
    }

    internal static class Installation
    {
        internal static string PublicKey { get { return Release.Resource("Release.pub").Trim(); } }
        internal static Release Bundled { get { return new Release(Release.Resource("Payload"), PublicKey); } }
        static string Root { get { return Integration.Root; } }

        internal static void CheckNotPlaying()
        {
            foreach (string image in new[] { Release.Game, Path.GetFileName(Release.Shipping) })
                foreach (var process in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(image)))
                    using (process)
                    {
                        try
                        {
                            if (process.MainModule.FileName.StartsWith(Root + "\\", Disk.IgnoreCase))
                                throw new BusyException();
                        }
                        catch (InvalidOperationException) {} // Already exited.
                        catch (System.ComponentModel.Win32Exception) { throw new BusyException(); }
                    }
        }

        internal static Disk.Slot Load()
        {
            Disk.CheckTree(Integration.Parent, Integration.Play);
            Disk.CheckTree(Integration.Parent, Integration.Remove);
            return Disk.Slot.Open(Root, PublicKey);
        }

        // Keep prior tools intact until a repair or upgrade commits.
        sealed class Replacement : IDisposable
        {
            readonly string target, backup;
            bool swapped, keep;

            internal Replacement(string file, string source)
            {
                target = file;
                string temp = Disk.Child(Root, "new-" + Disk.NewName());
                try
                {
                    File.Copy(source, temp, false);
                    if (File.Exists(target))
                    {
                        backup = Disk.Child(Root, "old-" + Disk.NewName());
                        File.Replace(temp, target, backup);
                    }
                    else File.Move(temp, target);
                    swapped = true;
                }
                finally { Disk.BestEffort(delegate { File.Delete(temp); }); }
            }

            internal void Commit() { keep = true; }

            public void Dispose()
            {
                if (!swapped) return;
                if (!keep)
                {
                    if (backup != null) File.Replace(backup, target, null);
                    else File.Delete(target);
                }
                else if (backup != null) Disk.BestEffort(delegate { File.Delete(backup); });
                swapped = false;
            }
        }

        internal static void Install(bool? automatic, bool? desktop)
        {
            string source = Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location);
            string archive = Disk.Child(source, "payload.zip");
            Release.Demand(!source.Equals(Root, Disk.IgnoreCase), "Run the setup program.");
            var package = Bundled;
            CheckNotPlaying();
            Integration.CheckOwner();
            var old = Load();
            if (old != null) Release.CheckVersion(old.Package, package);
            else
                Release.Demand(!File.Exists(Integration.Play) && !File.Exists(Integration.Remove),
                    "The installation folder already contains another launcher or uninstaller.");
            var next = new Disk.Slot(Root, "g" + Disk.NewName(), package,
                automatic ?? (old == null || old.Automatic), desktop ?? (old == null || old.Desktop));
            next.Stage(archive, CancellationToken.None);
            try
            {
                using (var launcher = new Replacement(Integration.Play, Assembly.GetExecutingAssembly().Location))
                using (var remove = new Replacement(Integration.Remove, Disk.Child(source, Integration.Uninstaller)))
                {
                    Switch(old, next);
                    launcher.Commit();
                    remove.Commit();
                }
            }
            catch
            {
                next.Retire(false);
                Disk.Empty(Root);
                throw;
            }
            if (old != null) old.Retire(false);
        }

        static void Switch(Disk.Slot old, Disk.Slot next)
        {
            CheckNotPlaying();
            try
            {
                Integration.Register(next);
                next.Activate(Root);
            }
            catch
            {
                // This path also covers a locked shortcut or a failed state swap.
                if (old != null) Integration.Register(old);
                else Integration.Unregister();
                throw;
            }
        }

        internal static Disk.Slot Update(Disk.Slot old, Release package, string archive, CancellationToken token)
        {
            CheckNotPlaying();
            return old.Upgrade(package, archive, token, next => Switch(old, next));
        }

        internal static void Uninstall()
        {
            CheckNotPlaying();
            var current = Load();
            Release.Demand(current != null, "Setup cannot identify this installation.");
            Integration.CheckOwner();
            // Refuse to remove another uninstaller or launcher in this directory.
            string source = Assembly.GetExecutingAssembly().Location;
            Release.Demand(!source.Equals(Integration.Play, Disk.IgnoreCase), "Run the uninstaller.");
            if (File.Exists(Integration.Play))
                Release.Demand(Release.HashFile(source) == Release.HashFile(Integration.Play),
                    "Run the uninstaller for the installed version.");
            Integration.Unregister();
            File.Delete(Integration.Play);
            File.Delete(Integration.Remove);
            File.Delete(Disk.Child(Root, "current"));
            current.Retire(false);
            Disk.Empty(Root);
        }
    }
}

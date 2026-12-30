using Microsoft.Win32;
using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.ComTypes;
using System.Text;

namespace Ruins.Setup
{
    // Everything belongs to the current user. Do not replace or remove an
    // existing link for a portable build or a developer's Unreal project.
    internal static class Integration
    {
        internal const string Title = "Ruins of Stalingrad";
        internal const string Launcher = "RuinsLauncher.exe";
        internal const string Uninstaller = "Uninstall.exe";
        internal const string Site = "https://tanks.sterkowitz.com/ruins/";
        internal const string RegistryPath = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\RuinsOfStalingrad";
        internal static readonly string Parent = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Programs");
        internal static readonly string Root = Path.Combine(Parent, Title);
        internal static readonly string Play = Disk.Child(Root, Launcher);
        internal static readonly string Remove = Disk.Child(Root, Uninstaller);

        [ComImport, Guid("00021401-0000-0000-C000-000000000046")]
        class ShellLink {}

        [ComImport, Guid("000214F9-0000-0000-C000-000000000046"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface ILink
        {
            void GetPath([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder dest, int size, IntPtr data, uint flags);
            void GetIDList(out IntPtr list);
            void SetIDList(IntPtr list);
            void GetDescription([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder dest, int size);
            void SetDescription([MarshalAs(UnmanagedType.LPWStr)] string text);
            void GetWorkingDirectory([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder dest, int size);
            void SetWorkingDirectory([MarshalAs(UnmanagedType.LPWStr)] string dir);
            void GetArguments([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder dest, int size);
            void SetArguments([MarshalAs(UnmanagedType.LPWStr)] string text);
            void GetHotkey(out short key);
            void SetHotkey(short key);
            void GetShowCmd(out int command);
            void SetShowCmd(int command);
            void GetIconLocation([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder dest, int size, out int index);
            void SetIconLocation([MarshalAs(UnmanagedType.LPWStr)] string file, int index);
            void SetRelativePath([MarshalAs(UnmanagedType.LPWStr)] string path, uint reserved);
            void Resolve(IntPtr window, uint flags);
            void SetPath([MarshalAs(UnmanagedType.LPWStr)] string path);
        }

        static bool OwnLink(string file)
        {
            if (!File.Exists(file) || (File.GetAttributes(file) & FileAttributes.ReparsePoint) != 0) return false;
            var link = (ILink)new ShellLink();
            try
            {
                ((IPersistFile)link).Load(file, 0);
                var buffer = new StringBuilder(1024);
                link.GetPath(buffer, buffer.Capacity, IntPtr.Zero, 4);
                return buffer.ToString().Equals(Play, Disk.IgnoreCase);
            }
            catch (COMException) { return false; }
            finally { Marshal.FinalReleaseComObject(link); }
        }

        static void Shortcut(Environment.SpecialFolder where, bool desired)
        {
            string folder = Environment.GetFolderPath(where, Environment.SpecialFolderOption.DoNotVerify);
            if (String.IsNullOrEmpty(folder)) return;
            if (desired) Directory.CreateDirectory(folder);
            string vacant = null;
            foreach (string name in new[] { Title, Title + " (Installed)", Title + " (Play)" })
            {
                string file = Disk.Child(folder, name + ".lnk");
                if (OwnLink(file))
                {
                    if (desired) return;
                    File.Delete(file);
                }
                else if (vacant == null && !File.Exists(file) && !Directory.Exists(file)) vacant = file;
            }
            if (!desired || vacant == null) return;
            var link = (ILink)new ShellLink();
            string temp = Disk.Child(folder, "Ruins-" + Disk.NewName() + ".lnk");
            try
            {
                link.SetPath(Play);
                link.SetWorkingDirectory(Root);
                link.SetDescription("Play Ruins of Stalingrad");
                link.SetIconLocation(Play, 0);
                ((IPersistFile)link).Save(temp, true);
                File.Move(temp, vacant);
            }
            finally
            {
                Marshal.FinalReleaseComObject(link);
                Disk.BestEffort(delegate { File.Delete(temp); });
            }
        }

        internal static void CheckOwner()
        {
            using (var key = Registry.CurrentUser.OpenSubKey(RegistryPath))
                Release.Demand(key == null || Root.Equals(key.GetValue("InstallLocation") as string, Disk.IgnoreCase),
                    "Another installation already uses this application name.");
        }

        internal static void Register(Disk.Slot game)
        {
            CheckOwner();
            using (var key = Registry.CurrentUser.CreateSubKey(RegistryPath))
            {
                key.SetValue("InstallLocation", Root);
                key.SetValue("DisplayName", Title);
                key.SetValue("DisplayVersion", game.Package.Version.ToString());
                key.SetValue("DisplayIcon", "\"" + Play + "\",0");
                key.SetValue("Publisher", "Ruins of Stalingrad");
                key.SetValue("URLInfoAbout", Site);
                key.SetValue("HelpLink", "https://github.com/andysterks/ruins-of-stalingrad/issues");
                key.SetValue("UninstallString", "\"" + Remove + "\"");
                key.SetValue("QuietUninstallString", "\"" + Remove + "\" /S");
                key.SetValue("EstimatedSize", (int)((game.Package.InstalledBytes +
                    new FileInfo(Play).Length + new FileInfo(Remove).Length + 1023) / 1024), RegistryValueKind.DWord);
                key.SetValue("NoModify", 1, RegistryValueKind.DWord);
                key.SetValue("NoRepair", 1, RegistryValueKind.DWord);
                key.SetValue("AutoUpdate", game.Automatic ? 1 : 0, RegistryValueKind.DWord);
                key.SetValue("DesktopShortcut", game.Desktop ? 1 : 0, RegistryValueKind.DWord);
            }
            Shortcut(Environment.SpecialFolder.Programs, true);
            Shortcut(Environment.SpecialFolder.DesktopDirectory, game.Desktop);
        }

        internal static void Unregister()
        {
            CheckOwner();
            Shortcut(Environment.SpecialFolder.Programs, false);
            Shortcut(Environment.SpecialFolder.DesktopDirectory, false);
            Registry.CurrentUser.DeleteSubKey(RegistryPath, false);
        }
    }
}

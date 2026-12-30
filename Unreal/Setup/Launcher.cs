using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Net;
using System.Reflection;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

[assembly: AssemblyTitle("Ruins of Stalingrad")]
[assembly: AssemblyProduct("Ruins of Stalingrad")]
[assembly: AssemblyDescription("Windows playtest launcher")]

namespace Ruins.Setup
{
    internal sealed class UpdateWindow : Form
    {
        readonly ProgressBar bar;
        readonly Label status;
        readonly Button skip;
        readonly CancellationTokenSource cancel = new CancellationTokenSource();
        readonly Release newer;
        bool busy;
        internal Disk.Slot Selected;

        internal UpdateWindow(Disk.Slot current, Release release)
        {
            newer = release;
            Selected = current;
            Text = Integration.Title;
            Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
            Font = new Font("Segoe UI", 10F);
            AutoScaleDimensions = new SizeF(96, 96);
            AutoScaleMode = AutoScaleMode.Dpi;
            ClientSize = new Size(462, 177);
            FormBorderStyle = FormBorderStyle.FixedDialog;
            StartPosition = FormStartPosition.CenterScreen;
            MaximizeBox = false;
            BackColor = Color.FromArgb(25, 33, 34);
            ForeColor = Color.FromArgb(251, 242, 220);
            Controls.Add(new Label { Left = 21, Top = 17, Width = 420, Height = 32,
                Font = new Font("Segoe UI Semibold", 15F), Text = "Updating to " + release.Version });
            status = new Label { Left = 23, Top = 56, Width = 419, Height = 24, Text = "Connecting to GitHub..." };
            bar = new ProgressBar { Left = 25, Top = 85, Width = 411, Height = 10 };
            skip = new Button { Left = 226, Top = 116, Width = 210, Height = 37, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(242,180,89), ForeColor = BackColor, Text = "Play installed version" };
            skip.FlatAppearance.BorderSize = 0;
            skip.Click += delegate { CancelDownload(); };
            Controls.AddRange(new Control[] { status, bar, skip });
            Shown += StartUpdate;
            FormClosing += delegate(object sender, FormClosingEventArgs e)
            {
                if (busy) { CancelDownload(); e.Cancel = true; }
            };
        }

        void CancelDownload()
        {
            if (!busy || !skip.Enabled) return;
            cancel.Cancel();
            skip.Enabled = false;
            status.Text = "Keeping your installed version...";
        }

        async void StartUpdate(object sender, EventArgs args)
        {
            busy = true;
            var token = cancel.Token;
            IProgress<int> change = new Progress<int>(value => {
                if (IsDisposed || token.IsCancellationRequested) return;
                bar.Value = value;
                status.Text = value == 100 ? "Verifying and installing game files..." :
                    String.Format("Downloading {0:0} MB   /   {1}%", newer.Bytes / 1000000.0, value);
                if (value == 100) skip.Enabled = false;
            });
            try { Selected = await Task.Run(() => Feed.Download(Selected, newer, change.Report, token)); }
            catch (Exception)
            {
                if (!token.IsCancellationRequested)
                    MessageBox.Show(this, "The update did not finish. You can play your installed version now. " +
                        "Try again later or download setup from the game page.", Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            finally { busy = false; cancel.Dispose(); Close(); }
        }
    }

    internal static class Launcher
    {
        static bool? Option(string[] args, string name)
        {
            if (Array.IndexOf(args, "--" + name) >= 0) return true;
            if (Array.IndexOf(args, "--no-" + name) >= 0) return false;
            return null;
        }

        [STAThread]
        static int Main(string[] args)
        {
            string mode = args.Length == 0 ? "" : args[0];
            bool interactive = mode == "" || mode == "--offline";
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            try
            {
                bool acquired;
                using (var guard = new Mutex(true, @"Local\RuinsOfStalingrad-Install-or-Launch", out acquired))
                {
                    if (!acquired) throw new BusyException();
                    try
                    {
                        if (mode == "--install")
                        {
                            Installation.Install(Option(args, "automatic"), Option(args, "desktop"));
                            return 0;
                        }
                        if (mode == "--remove") { Installation.Uninstall(); return 0; }
                        Release.Demand(Assembly.GetExecutingAssembly().Location.Equals(Integration.Play, Disk.IgnoreCase),
                            "Use the shortcut created by setup.");
                        var current = Installation.Load();
                        Release.Demand(current != null, "Run setup again to repair the installation.");
                        Release.CheckVersion(Installation.Bundled, current.Package);
                        if (mode == "--verify") { current.Verify(true); return 0; }
                        if (mode == "--check")
                        {
                            var found = Feed.Fetch(CancellationToken.None);
                            Release.CheckVersion(current.Package, found);
                            return found.Version == current.Package.Version ? 0 : 10;
                        }
                        if (!interactive) return 2;
                        Installation.CheckNotPlaying();
                        if (current.Automatic && mode != "--offline")
                        {
                            var newer = Feed.Probe(Feed.Fetch, 2500);
                            if (newer != null && newer.Version > current.Package.Version)
                                using (var form = new UpdateWindow(current, newer))
                                {
                                    form.ShowDialog();
                                    current = form.Selected;
                                }
                        }
                        current.Verify(false);
                        using (Process.Start(new ProcessStartInfo(current.Exe, "-d3d11 -nosplash") {
                            WorkingDirectory = current.Folder, UseShellExecute = false })) {}
                        return 0;
                    }
                    finally { guard.ReleaseMutex(); }
                }
            }
            catch (Exception ex)
            {
                if (interactive)
                {
                    string help = ex is BusyException ? ex.Message :
                        "The game could not start. Run the latest setup again to repair it.\n\n" + ex.Message;
                    MessageBox.Show(help, Integration.Title, MessageBoxButtons.OK, MessageBoxIcon.Information);
                }
                if (ex is BusyException) return 11;
                if (ex is InvalidDataException) return 12;
                if (ex is UnauthorizedAccessException) return 13;
                if (ex is IOException) return 14;
                return 15;
            }
        }
    }
}

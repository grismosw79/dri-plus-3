using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using Frosty.Core;
using Frosty.Core.Attributes;
using FrostySdk;
using FrostySdk.Interfaces;

[assembly: AssemblyTitle("DRI+ 3.1")]
[assembly: AssemblyProduct("DRI+")]
[assembly: AssemblyDescription("Frosty Manager integration for the DRI+ 3.1 offline dynasty runtime")]
[assembly: AssemblyVersion("3.1.0.3")]
[assembly: AssemblyFileVersion("3.1.0.3")]
[assembly: AssemblyInformationalVersion("3.1.0.3-tu1210-t2")]
[assembly: PluginDisplayName("DRI+ 3.1")]
[assembly: PluginAuthor("DRI+")]
[assembly: PluginVersion("3.1 TU1210 T2")]
[assembly: RegisterExecutionAction(typeof(DriPlus.FrostyLaunch))]

namespace DriPlus
{
    public sealed class FrostyLaunch : ExecutionAction
    {
        private static readonly LaunchWatcher Watcher = new LaunchWatcher(new GameHost());

        public override Action<ILogger, PluginManagerType, CancellationToken> PreLaunchAction
        {
            get { return BeforeLaunch; }
        }
        public override Action<ILogger, PluginManagerType, CancellationToken> PostLaunchAction
        {
            get { return AfterLaunch; }
        }
        private static void BeforeLaunch(ILogger logger, PluginManagerType manager, CancellationToken token)
        {
            Arm(manager, token, true);
        }
        private static void AfterLaunch(ILogger logger, PluginManagerType manager, CancellationToken token)
        {
            Arm(manager, token, false);
        }
        private static void Arm(PluginManagerType manager, CancellationToken token, bool before)
        {
            if (manager != PluginManagerType.ModManager || token.IsCancellationRequested ||
                !ProfilesLibrary.IsLoaded(ProfileVersion.CollegeFootball27)) return;
            try { Watcher.OnCallback(token, before); }
            catch (Exception ex) { FailureReport.EarlyFailure(ex); }
        }
        internal static ActivationResult StartSession(Process game, DateTime gameStarted, string log,
            Func<bool> current, Action monitorStarted)
        {
            if (game.HasExited) return ActivationResult.GameExited;
            int gameId = game.Id;
            string directory = Payload.RuntimeDirectory();
            Payload.Prepare(directory);
            var start = new ProcessStartInfo(Path.Combine(directory, Payload.Launcher), "active")
            {
                WorkingDirectory = directory, UseShellExecute = false, CreateNoWindow = true,
                RedirectStandardOutput = true, RedirectStandardError = true
            };
            // Monitor output is redirected so the plugin can wait until the CSV
            // and both component logs have actually opened before it reports READY.
            using (var child = new Process { StartInfo = start })
            {
                var output = new MonitorOutput();
                child.OutputDataReceived += (s, e) => output.Read(e.Data, true);
                child.ErrorDataReceived += (s, e) => output.Read(e.Data, false);
                if (!current()) return ActivationResult.Cancelled;
                if (game.HasExited) return ActivationResult.GameExited;
                if (!child.Start()) throw new IOException("The gameplay monitor could not start.");
                monitorStarted();
                child.BeginOutputReadLine();
                child.BeginErrorReadLine();
                Payload.Note(log, "RM18R22 monitor started.");
                bool shown = false;
                while (!child.HasExited)
                {
                    if (output.WaitReady(350) && !game.HasExited && !child.HasExited)
                    {
                        if (!Payload.HasReceipt(directory, gameId, gameStarted, true))
                            throw new IOException("The monitor started but its matching activation receipt could not be verified. Close the game before loading a save. Diagnostics are in " + directory);
                        shown = true;
                        Payload.Note(log, "READY. Monitor logs opened and current activation receipt verified.");
                        Dialog.Ready();
                    }
                    if (shown) { child.WaitForExit(); break; }
                }
                child.WaitForExit();
                var exit = child.ExitCode;
                string details = output.Recent();
                Payload.Note(log, "RM18R22 monitor exit " + exit + Environment.NewLine + details);
                // 16 and 17 come from the original monitor after it has displayed its own error.
                if ((exit != 0 && exit != 16 && exit != 17) || (!shown && exit == 0 && !game.HasExited))
                    Dialog.Error(FailureReport.Message(output.FailureCode(exit), output.Detail(exit)));
            }
            return ActivationResult.Handled;
        }
    }

    internal sealed class MonitorOutput
    {
        private readonly StringBuilder tail = new StringBuilder();
        private bool activated, monitoring;
        private string activationFailure;
        private string reportedDetail;
        internal void Read(string line, bool stdout)
        {
            if (line == null) return;
            lock (tail)
            {
                tail.AppendLine(line);
                if (stdout && reportedDetail == null)
                {
                    if (line == "Could not read or hash the game executable. No patch was installed.")
                        reportedDetail = "DRI could not read CollegeFB27.exe to verify its version.";
                    else if (line == "Unsupported game executable. No patch was installed.")
                        reportedDetail = "The game executable was read successfully. Its build does not match a version supported by DRI+ 3.1.";
                    else if (line.StartsWith("Required runtime cache folders are missing.", StringComparison.Ordinal))
                        reportedDetail = "A required DRI runtime cache folder is missing.";
                    else if (line.StartsWith("Cannot open game process (Windows error ", StringComparison.Ordinal))
                    {
                        int end = line.IndexOf(')');
                        uint winError;
                        const string prefix = "Cannot open game process (Windows error ";
                        if (end > prefix.Length && uint.TryParse(line.Substring(prefix.Length, end - prefix.Length), NumberStyles.None, CultureInfo.InvariantCulture, out winError))
                            reportedDetail = "Windows refused to open the game session. Windows error " + winError.ToString(CultureInfo.InvariantCulture) + ".";
                    }
                }
                const string refusal = "DRI+ 3.1 refused activation (code ";
                if (stdout && activationFailure == null && line.StartsWith(refusal, StringComparison.Ordinal))
                {
                    int end = line.IndexOf(')', refusal.Length);
                    uint code;
                    if (end > refusal.Length && uint.TryParse(line.Substring(refusal.Length, end - refusal.Length),
                        NumberStyles.None, CultureInfo.InvariantCulture, out code))
                        activationFailure = "ACTIVATION-" + code.ToString(CultureInfo.InvariantCulture);
                }
                if (tail.Length > 4200) tail.Remove(0, tail.Length - 3200);
                if (stdout && line.StartsWith("DRI+ 3.1 READY:", StringComparison.Ordinal)) activated = true;
                if (stdout && activated && line.StartsWith("DRI_MONITOR_READY:", StringComparison.Ordinal))
                {
                    monitoring = true;
                    Monitor.PulseAll(tail);
                }
            }
        }
        internal bool WaitReady(int milliseconds)
        {
            lock (tail) { if (!monitoring) Monitor.Wait(tail, milliseconds); return monitoring; }
        }
        internal string Recent() { lock (tail) { return tail.ToString(); } }
        internal string Detail(int exit)
        {
            lock (tail)
            {
                if (activationFailure != null) return FailureReport.Describe(activationFailure);
                return reportedDetail ?? FailureReport.Describe("MONITOR-" + exit.ToString(CultureInfo.InvariantCulture));
            }
        }
        internal string FailureCode(int exit)
        {
            lock (tail) { return activationFailure ?? ("MONITOR-" + exit.ToString(CultureInfo.InvariantCulture)); }
        }
    }

    internal static class FailureReport
    {
        internal static string ExceptionCode(string stage, Exception error)
        {
            var native = error as System.ComponentModel.Win32Exception;
            return stage + (native == null
                ? "/0x" + error.HResult.ToString("X8", CultureInfo.InvariantCulture)
                : "/WIN32-" + native.NativeErrorCode.ToString(CultureInfo.InvariantCulture));
        }
        internal static string Describe(string code)
        {
            switch (code)
            {
                case "LAUNCH-NO-PRE": return "Frosty sent its post-launch event without a matching pre-launch event. Start CFB27 again through Frosty.";
                case "LAUNCH-WINDOW-TIMEOUT": return "Frosty finished launching, but DRI did not see one stable CFB27 game window before the timeout.";
                case "MONITOR-0": return "The monitor exited before it confirmed that this game session was ready.";
                case "MONITOR-3": return "The monitor could not identify exactly one running CFB27 game.";
                case "MONITOR-4": return "The monitor could not find the CFB27 game module in that session.";
                case "MONITOR-5": return "The monitor could not locate its runtime folder or required caches.";
                case "MONITOR-6": return "The monitor stopped while verifying the game executable.";
                case "MONITOR-7": return "The runtime DLL failed verification against the monitor bundled with DRI+ 3.1.";
                case "MONITOR-8": return "A DRI runtime from a different folder is already loaded.";
                case "MONITOR-9": return "Windows refused access to the running game session.";
                case "MONITOR-10": return "The monitor could not start or communicate with the DRI runtime.";
                case "ACTIVATION-19": return "An earlier DRI runtime was already loaded in this game session.";
                case "ACTIVATION-21": return "This game session had already initialized DRI.";
                case "ACTIVATION-113": return "The position and development compatibility check failed.";
                case "ACTIVATION-213": return "The enrollment capacity compatibility check failed.";
                case "ACTIVATION-313": return "The roster management compatibility check failed.";
                case "ACTIVATION-413": return "The recruiting reservation compatibility check failed.";
            }
            uint value;
            const string prefix = "ACTIVATION-";
            if (code.StartsWith(prefix, StringComparison.Ordinal) &&
                uint.TryParse(code.Substring(prefix.Length), NumberStyles.None, CultureInfo.InvariantCulture, out value))
            {
                string[] modules = { "", "Recruiting and coaching carousel", "Recruiting reservations", "Enrollment capacity", "Positions and development", "Roster management" };
                uint group = value / 1000;
                if (group > 0 && group < modules.Length)
                {
                    string stage = modules[group] + " initialization";
                    if (value == 1015) return stage + " stopped while enabling the gameplay changes. The runtime could not complete this operation safely in the current game session.";
                    if (value == 1012) return stage + " could not open its session log.";
                    if (value == 1014) return stage + " could not allocate session working storage.";
                    if (value == 1013 || value == 4013 || value == 5013) return stage + " found an incompatible game build or data layout.";
                    if (value == 4015 || value == 5015) return stage + " could not finish enabling the component.";
                    return stage + " returned status " + (value % 1000).ToString(CultureInfo.InvariantCulture) + ".";
                }
                return "The DRI runtime declined activation; the component did not supply a more specific reason.";
            }
            return "The gameplay monitor stopped. The session log contains its last recorded operation.";
        }
        internal static string Message(string code, string detail = null)
        {
            return "Error code: " + code + "\n" + (detail ?? Describe(code)) +
                "\n\nStop advancing and close the game. Run COLLECT-DRI-DIAGNOSTICS.cmd and send the ZIP with your last good dynasty save.";
        }
        internal static string ExceptionDetail(string operation, Exception error)
        {
            var win = error as System.ComponentModel.Win32Exception;
            string reason;
            if (win != null) reason = new System.ComponentModel.Win32Exception(win.NativeErrorCode).Message;
            else if (error.Message == "The gameplay monitor could not start." ||
                     error.Message == "Windows Local AppData is unavailable." ||
                     error.Message.StartsWith("The embedded DRIPlus3-", StringComparison.Ordinal) ||
                     error.Message.StartsWith("Missing embedded component DRIPlus3-", StringComparison.Ordinal))
                reason = error.Message;
            else if (error.Message.StartsWith("The monitor started but its matching activation receipt", StringComparison.Ordinal))
                reason = "The monitor started, but its receipt did not match this game session.";
            else if (error is UnauthorizedAccessException) reason = "Windows denied access.";
            else if (error is FileNotFoundException || error is DirectoryNotFoundException) reason = "A required file or directory could not be found.";
            else if (error is IOException) reason = "Windows reported a file or device I/O error.";
            else reason = "The launch watcher encountered " + error.GetType().Name + ".";
            return operation + ". " + reason;
        }
        internal static void EarlyFailure(Exception error)
        {
            string log = null;
            try { log = Payload.OpenLaunchLog("Launch watcher failed: " + error); }
            catch (Exception) { /* The screenshot remains available if logging is blocked. */ }
            Dialog.Error(Message(ExceptionCode("LAUNCH-WATCHER", error), ExceptionDetail("Preparing the Frosty launch watcher", error)));
        }
    }

    internal sealed class Claim : IDisposable
    {
        private readonly Mutex owner;
        private Claim(Mutex mutex) { owner = mutex; }
        internal static Claim TryCreate(string session, DateTime gameStarted, int gameId)
        {
            bool created;
            var mutex = new Mutex(false, @"Local\DRIPlus3.Frosty." + session, out created);
            try
            {
                // A restarted MMC can see a still-running game. A receipt written
                // in that game's lifetime proves a prior activation attempt.
                if (!created || Payload.HasReceipt(Payload.RuntimeDirectory(), gameId, gameStarted, false))
                {
                    mutex.Dispose();
                    return null;
                }
                return new Claim(mutex);
            }
            catch { mutex.Dispose(); throw; }
        }
        public void Dispose() { owner.Dispose(); }
    }

    internal static class Payload
    {
        internal const string Launcher = "DRIPlus3-RM18R22.exe";
        internal const string Runtime = "DRIPlus3-RM18R22.dll";
        internal const string RuntimeHash = "2eb8c637c0f63946930b2d03ad521200f69acff3af350da3e91c4144f3711c59";
        internal const string LauncherHash = "04312c690947a9b2a14136b0ec5a658c8cd21149fe8e24177238b020dbc05df0";
        private static readonly string[] CacheNames = { "HC-Hire-Cache", "HS-Plan-Cache", "EPS1-Cache", "Portal-Cache" };

        internal static string RuntimeDirectory()
        {
            string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
            if (string.IsNullOrEmpty(local)) throw new IOException("Windows Local AppData is unavailable.");
            return Path.Combine(local, "DRIPlus", "CFB27", "Runtime");
        }
        private static readonly object LogLock = new object();
        internal static string OpenLaunchLog(string firstEvent)
        {
            string dir = RuntimeDirectory();
            Directory.CreateDirectory(dir);
            string name = "Frosty-R22_" + DateTime.UtcNow.ToString("yyyyMMdd_HHmmss_fff", CultureInfo.InvariantCulture)
                + "_" + Guid.NewGuid().ToString("N") + ".txt";
            string path = Path.Combine(dir, name);
            File.WriteAllText(path, DateTime.UtcNow.ToString("o") + " " + firstEvent + Environment.NewLine);
            return path;
        }
        internal static void Note(string log, string message)
        {
            lock (LogLock)
            {
                try { File.AppendAllText(log, DateTime.UtcNow.ToString("o") + " " + message + Environment.NewLine); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
        }
        internal static void Prepare(string directory)
        {
            Directory.CreateDirectory(directory);
            foreach (string name in CacheNames) Directory.CreateDirectory(Path.Combine(directory, name));
            Install(directory, Runtime, RuntimeHash);
            Install(directory, Launcher, LauncherHash);
        }
        private static string HashOf(string path)
        {
            using (var input = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read))
            using (var sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(input)).Replace("-", "").ToLowerInvariant();
        }
        private static void Install(string directory, string name, string hash)
        {
            string dest = Path.Combine(directory, name);
            if (File.Exists(dest) && HashOf(dest) == hash) return;
            string staging = dest + "." + Guid.NewGuid().ToString("N") + ".tmp";
            try
            {
                using (var payload = typeof(Payload).Assembly.GetManifestResourceStream("DRIPlus." + name))
                using (var copy = new FileStream(staging, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                {
                    if (payload == null) throw new IOException("Missing embedded component " + name);
                    payload.CopyTo(copy);
                    copy.Flush(true);
                }
                if (HashOf(staging) != hash) throw new IOException("The embedded " + name + " failed its checksum.");
                try
                {
                    if (File.Exists(dest)) File.Replace(staging, dest, null);
                    else File.Move(staging, dest);
                }
                catch (IOException) { if (!File.Exists(dest) || HashOf(dest) != hash) throw; }
            }
            finally { if (File.Exists(staging)) File.Delete(staging); }
        }
        internal static bool HasReceipt(string directory, int pid, DateTime sinceUtc, bool requireReady)
        {
            if (!Directory.Exists(directory)) return false;
            string expectedPid = "process_id=" + pid.ToString(CultureInfo.InvariantCulture);
            foreach (string path in Directory.GetFiles(directory, "RM18R22_Receipt_*_" + pid + ".txt"))
            {
                if (File.GetLastWriteTimeUtc(path) < sinceUtc) continue;
                var lines = File.ReadAllLines(path);
                if (Array.IndexOf(lines, "build=RM18R22_RELEASE") >= 0 &&
                    Array.IndexOf(lines, "mode=ACTIVE") >= 0 &&
                    (!requireReady || Array.IndexOf(lines, "initialize_result=0") >= 0) &&
                    Array.IndexOf(lines, expectedPid) >= 0 &&
                    Array.IndexOf(lines, "combined_dll_sha256=" + RuntimeHash) >= 0) return true;
            }
            return false;
        }
    }

    internal static class Dialog
    {
        [DllImport("user32.dll", CharSet = CharSet.Unicode, ExactSpelling = true)]
        private static extern int MessageBoxW(IntPtr owner, string message, string title, uint flags);
        private const uint Foreground = 0x00010000 | 0x00040000;
        internal static void Ready()
        {
            MessageBoxW(IntPtr.Zero, "DRI+ 3.1 activated automatically and the gameplay monitor is running. You can load your prepared offline dynasty.",
                "DRI+ 3.1 | Ready", Foreground | 0x40);
        }
        internal static void Error(string message) { MessageBoxW(IntPtr.Zero, message, "DRI+ 3.1 | Error", Foreground | 0x10); }
    }
}

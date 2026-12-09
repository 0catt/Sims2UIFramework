using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Text.RegularExpressions;
using Microsoft.Win32;

static class Program
{
    const string SteamAppId = "3314070";

    static int Main(string[] args)
    {
        string gameFolder = null, outFolder = null;
        bool noOpen = false;
        for (int i = 0; i < args.Length; i++)
        {
            string arg = args[i];
            if ((arg == "--game" || arg == "-g") && i + 1 < args.Length) gameFolder = args[++i];
            else if ((arg == "--out" || arg == "-o") && i + 1 < args.Length) outFolder = args[++i];
            else if (arg == "--no-open") noOpen = true;
            else if (arg == "--help" || arg == "-h" || arg == "/?")
            {
                Console.WriteLine("ExportGameImages [--game <game folder>] [--out <output folder>] [--no-open]");
                return 0;
            }
        }

        gameFolder = gameFolder != null ? CheckGameFolder(gameFolder) : FindGameFolder();
        while (gameFolder == null)
        {
            Console.WriteLine("Could not find The Sims 2 Legacy Collection or Ultimate Collection.");
            Console.Write("Paste the game's install folder or press Enter to quit: ");
            string answer = Console.ReadLine();
            if (string.IsNullOrWhiteSpace(answer)) return 1;
            gameFolder = CheckGameFolder(answer);
            if (gameFolder == null) Console.WriteLine("That folder does not look like a Legacy or Ultimate Collection install.");
        }
        if (string.IsNullOrWhiteSpace(outFolder)) outFolder = AppDomain.CurrentDomain.BaseDirectory;
        outFolder = Path.GetFullPath(outFolder);

        Console.WriteLine("Game folder: " + gameFolder + " (" + Sims2GameImages.GameName(gameFolder) + ")");
        Console.WriteLine("Output folder: " + outFolder);
        try
        {
            Console.WriteLine(Sims2GameImages.Run(gameFolder, outFolder));
        }
        catch (Exception error)
        {
            Console.WriteLine("Export failed: " + error.Message);
            if (!noOpen) Wait();
            return 1;
        }

        string page = Path.Combine(outFolder, "index.html");
        if (!noOpen)
        {
            Console.WriteLine("Opening " + page);
            try { Process.Start(new ProcessStartInfo(page) { UseShellExecute = true }); }
            catch (Exception error) { Console.WriteLine("Could not open the page: " + error.Message); }
            Wait();
        }
        return 0;
    }

    static void Wait()
    {
        Console.WriteLine("Press Enter to close.");
        Console.ReadLine();
    }

    static string CheckGameFolder(string folder)
    {
        if (string.IsNullOrWhiteSpace(folder)) return null;
        folder = folder.Trim().Trim('"').TrimEnd('\\', '/');
        for (int i = 0; i < 4 && !string.IsNullOrEmpty(folder); i++)
        {
            if (Sims2GameImages.IsGameFolder(folder)) return folder;
            folder = Path.GetDirectoryName(folder);
        }
        return null;
    }

    static string ReadValue(RegistryKey root, string path, string name)
    {
        try
        {
            using (var key = root.OpenSubKey(path))
                return key?.GetValue(name) as string;
        }
        catch
        {
            return null;
        }
    }

    static string FindGameFolder()
    {
        string steam = null;
        foreach (var (root, path) in new[] {
            (Registry.CurrentUser, @"Software\Valve\Steam"),
            (Registry.LocalMachine, @"SOFTWARE\WOW6432Node\Valve\Steam"),
            (Registry.LocalMachine, @"SOFTWARE\Valve\Steam") })
        {
            steam = ReadValue(root, path, "SteamPath") ?? ReadValue(root, path, "InstallPath");
            if (steam != null) break;
        }
        if (steam != null)
        {
            steam = steam.Replace('/', '\\');
            var libraries = new List<string> { steam };
            string list = Path.Combine(steam, "steamapps", "libraryfolders.vdf");
            if (File.Exists(list))
                foreach (Match match in Regex.Matches(File.ReadAllText(list), "\"path\"\\s+\"([^\"]+)\""))
                    libraries.Add(match.Groups[1].Value.Replace("\\\\", "\\"));
            foreach (string library in libraries)
            {
                string manifest = Path.Combine(library, "steamapps", "appmanifest_" + SteamAppId + ".acf");
                if (!File.Exists(manifest)) continue;
                var match = Regex.Match(File.ReadAllText(manifest), "\"installdir\"\\s+\"([^\"]+)\"");
                if (!match.Success) continue;
                string found = CheckGameFolder(Path.Combine(library, "steamapps", "common", match.Groups[1].Value));
                if (found != null) return found;
            }
        }

        foreach (var (root, path) in new[] {
            (Registry.LocalMachine, @"SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall"),
            (Registry.LocalMachine, @"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall"),
            (Registry.CurrentUser, @"Software\Microsoft\Windows\CurrentVersion\Uninstall") })
        {
            string found = CheckGameFolder(ReadValue(root, path + @"\Steam App " + SteamAppId, "InstallLocation"));
            if (found != null) return found;
        }

        foreach (string path in new[] { @"SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\App Paths\Sims2EP9.exe",
            @"SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\Sims2EP9.exe" })
        {
            string found = CheckGameFolder(ReadValue(Registry.LocalMachine, path, "Path"));
            if (found != null) return found;
        }

        foreach (string path in new[] { @"SOFTWARE\WOW6432Node\EA Games", @"SOFTWARE\EA Games",
            @"SOFTWARE\WOW6432Node\Electronic Arts", @"SOFTWARE\Electronic Arts" })
        {
            string[] names;
            try
            {
                using (var key = Registry.LocalMachine.OpenSubKey(path))
                    names = key?.GetSubKeyNames() ?? new string[0];
            }
            catch
            {
                continue;
            }
            foreach (string name in names)
            {
                if (!name.Contains("Sims 2")) continue;
                foreach (string value in new[] { "Install Dir", "InstallLocation", "Folder" })
                {
                    string found = CheckGameFolder(ReadValue(Registry.LocalMachine, path + "\\" + name, value));
                    if (found != null) return found;
                }
            }
        }
        return null;
    }
}

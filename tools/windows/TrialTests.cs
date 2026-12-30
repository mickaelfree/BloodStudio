// SPDX-License-Identifier: GPL-3.0-only
using System;
using System.IO;
using System.Globalization;

internal static class TrialTests {
    static void Check(bool value) {
        if (!value) throw new Exception("Test failed");
    }

    static void Main() {
        System.Threading.Thread.CurrentThread.CurrentCulture = CultureInfo.GetCultureInfo("fr-FR");
        Check(Trial.ValidTag("bridge-13"));
        foreach (string bad in new [] { "", "+cmd", "=123", "test,2", "jeu\n", "@new", "C:\\test" })
            Check(!Trial.ValidTag(bad));
        var trial = new Trial("Roblox Studio", "bridge-13", "full");
        trial.Sample(2, 1572864);
        trial.Sample(3, 1048576);
        trial.Mark(100); trial.Mark(120); trial.Mark(150); trial.Mark(195);
        Check(!trial.Done);
        trial.Mark(340);
        Check(trial.Done);
        Check(trial.Row().EndsWith(",Roblox Studio,bridge-13,full,100,30,145,340,3,1.50,2"));
        foreach (string mode in new [] { "play", "ai", "ready" }) {
            var single = new Trial("Rustudio", "demo", mode);
            single.Mark(350);
            Check(single.Done && single.Row().Split(',').Length == 11);
            string fields = mode == "play" ? ",350," : mode == "ai" ? ",,350" : "350,,";
            Check(single.Row().EndsWith("," + mode + "," + fields + ",350,,,0"));
        }
        var dir = Path.Combine(Path.GetTempPath(), "trial-test-" + Guid.NewGuid().ToString("N"));
        var file = Path.Combine(dir, "trials.csv");
        try {
            trial.Save(file); trial.Save(file);
            var lines = File.ReadAllLines(file);
            Check(lines.Length == 3 && lines[0] == Trial.Header);
            Check(lines[1] == trial.Row() && lines[2] == trial.Row());
            File.WriteAllText(file, "unknown");
            try { trial.Save(file); throw new Exception("Bad header accepted"); }
            catch (InvalidDataException) {}
            Check(File.ReadAllText(file) == "unknown");
        } finally {
            if (File.Exists(file)) File.Delete(file);
            if (Directory.Exists(dir)) Directory.Delete(dir);
        }
        Console.WriteLine("OK: phases, CSV fields, missing samples, labels, decimal format, file append and header checks");
    }
}

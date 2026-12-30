// SPDX-License-Identifier: GPL-3.0-only
using System;
using System.IO;
using System.Drawing;
using System.Diagnostics;
using System.Windows.Forms;

internal sealed class Mesurer : Form {
    static readonly string[] Names = { "RobloxStudioBeta", "rustudio", "bloodstudio" };
    static readonly string[] Modes = { "full", "ready", "play", "ai" };
    static readonly string[] StartLabels = { "Démarrer le cycle", "Démarrer l’ouverture", "Je lance Play", "J’envoie la demande IA" };
    static readonly string[] Marks = { "Éditeur prêt", "Je lance Play", "Je peux jouer", "J’envoie la demande IA", "Résultat IA vérifié" };
    static readonly string[] Hints = {
        "Ouvre la scène. Clique dès que tu peux sélectionner un bloc.",
        "Prépare le test. Clique ici juste avant de lancer Play dans l’éditeur.",
        "Lance le test. Clique ici dès que le personnage répond.",
        "Prépare la demande. Clique ici juste avant de l’envoyer.",
        "Clique dès que la modification demandée est vérifiée dans l’éditeur."
    };
    readonly ComboBox editor = new ComboBox(), mode = new ComboBox();
    readonly TextBox scenario = new TextBox(), process = new TextBox();
    readonly Label hint = new Label(), time = new Label(), status = new Label();
    readonly Button mark = new Button(), cancel = new Button(), folder = new Button();
    readonly Timer timer = new Timer();
    readonly Stopwatch clock = new Stopwatch();
    readonly string directory = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "BloodStudio");
    Trial trial;
    long nextSample;

    void Place(Control c, int x, int y, int w, int h, string text) {
        c.SetBounds(x, y, w, h);
        c.Text = text;
        Controls.Add(c);
    }

    Mesurer() {
        Text = "BloodStudio   /   Mesure locale";
        Font = new Font("Segoe UI", 10F);
        ClientSize = new Size(524, 424);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        AutoScaleMode = AutoScaleMode.Dpi;
        TopMost = true;
        Place(new Label(), 18, 14, 220, 22, "Éditeur");
        Place(new Label(), 266, 14, 240, 22, "Mesure");
        Place(editor, 18, 38, 232, 30, "");
        Place(mode, 266, 38, 240, 30, "");
        editor.DropDownStyle = mode.DropDownStyle = ComboBoxStyle.DropDownList;
        editor.Items.AddRange(new string[] { "Roblox Studio", "Rustudio", "BloodStudio" });
        mode.Items.AddRange(new string[] { "Cycle complet", "Ouverture", "Play", "Tour IA" });
        Place(new Label(), 18, 78, 232, 22, "Scénario sans nom privé");
        Place(new Label(), 266, 78, 240, 22, "Processus sans .exe");
        Place(scenario, 18, 101, 232, 28, "skybridge-13");
        Place(process, 266, 101, 240, 28, Names[0]);
        scenario.MaxLength = process.MaxLength = 48;
        Place(time, 18, 138, 488, 48, "0,0 s");
        time.Font = new Font("Segoe UI", 22F, FontStyle.Bold);
        time.ForeColor = Color.FromArgb(22, 87, 100);
        Place(hint, 18, 193, 488, 46, "");
        Place(mark, 18, 241, 349, 47, "");
        mark.BackColor = Color.FromArgb(19, 88, 98);
        mark.ForeColor = Color.White;
        mark.FlatStyle = FlatStyle.Flat;
        Place(cancel, 377, 241, 129, 47, "Annuler");
        Place(status, 18, 302, 488, 57, "Les durées sont marquées à la main. Aucun envoi de données.");
        Place(folder, 18, 363, 488, 40, "Ouvrir le dossier du CSV");
        editor.SelectedIndexChanged += delegate { process.Text = Names[editor.SelectedIndex]; };
        mode.SelectedIndexChanged += delegate { Reset(); };
        mark.Click += delegate { Advance(); };
        cancel.Click += delegate { Reset(); status.Text = "Essai annulé. Aucune ligne enregistrée."; };
        folder.Click += delegate {
            try {
                Directory.CreateDirectory(directory);
                Process.Start(new ProcessStartInfo(directory) { UseShellExecute = true });
            } catch (Exception ex) { status.Text = ex.Message; }
        };
        timer.Interval = 100;
        timer.Tick += delegate {
            time.Text = clock.Elapsed.TotalSeconds.ToString("F1") + " s";
            if (clock.ElapsedMilliseconds >= nextSample) {
                Sample();
                nextSample = clock.ElapsedMilliseconds + 500;
            }
        };
        FormClosing += delegate(object sender, FormClosingEventArgs e) {
            if (trial != null && MessageBox.Show("Quitter et abandonner cet essai ?", Text, MessageBoxButtons.YesNo) != DialogResult.Yes)
                e.Cancel = true;
        };
        editor.SelectedIndex = mode.SelectedIndex = 0;
    }

    void Reset() {
        timer.Stop();
        clock.Reset();
        trial = null;
        editor.Enabled = mode.Enabled = scenario.Enabled = process.Enabled = true;
        cancel.Enabled = false;
        int n = mode.SelectedIndex;
        mark.Text = StartLabels[n];
        hint.Text = n == 3 ? Hints[3] : n == 2 ? Hints[1] : "Prépare le fichier. Démarre juste avant de l’ouvrir dans l’éditeur.";
        time.Text = "0,0 s";
    }

    void Sample() {
        int count = 0;
        long bytes = 0;
        try {
            foreach (Process item in Process.GetProcessesByName(process.Text)) {
                using (item) {
                    try {
                        long resident = item.WorkingSet64;
                        if (resident > 0) { count++; bytes += resident; }
                    } catch (InvalidOperationException) {}
                      catch (System.ComponentModel.Win32Exception) {}
                }
            }
        } catch (InvalidOperationException) { count = 0; }
          catch (System.ComponentModel.Win32Exception) { count = 0; }
        trial.Sample(count, bytes);
        status.Text = count == 0 ? "Aucun processus mesurable. Vérifie le nom dans le Gestionnaire des tâches."
            : String.Format("{0} processus    /    {1:F1} Mio résidents", count, bytes / 1048576.0);
    }

    void Advance() {
        if (trial == null) {
            if (!Trial.ValidTag(scenario.Text) || !Trial.ValidTag(process.Text)) {
                status.Text = "Utilise 1 à 48 caractères parmi A-Z, a-z, 0-9, point, tiret et souligné. Commence par une lettre ou un chiffre.";
                return;
            }
            if (editor.SelectedIndex == 2 && (mode.SelectedIndex == 0 || mode.SelectedIndex == 2)) {
                status.Text = "Cette version de BloodStudio ne prend pas en charge Play.";
                return;
            }
            trial = new Trial(editor.Text, scenario.Text, Modes[mode.SelectedIndex]);
            editor.Enabled = mode.Enabled = scenario.Enabled = process.Enabled = false;
            cancel.Enabled = true;
            nextSample = 0;
            clock.Restart();
            timer.Start();
        } else if (!trial.Done) {
            long elapsed = clock.ElapsedMilliseconds;
            if (elapsed < 100) return;
            trial.Mark(elapsed);
        }
        if (!trial.Done) {
            mark.Text = Marks[trial.Step];
            hint.Text = Hints[trial.Step];
            return;
        }
        timer.Stop();
        clock.Stop();
        try {
            trial.Save(Path.Combine(directory, "trials.csv"));
            string[] cells = trial.Row().Split(',');
            Reset();
            time.Text = cells[7] + " ms";
            status.Text = "Essai enregistré dans trials.csv. " + (cells[10] == "0" ?
                "Aucun échantillon de mémoire." : "Pic observé de " + cells[9] + " Mio.");
        } catch (Exception ex) {
            status.Text = "Écriture impossible. " + ex.Message;
            mark.Text = "Réessayer l’enregistrement";
            hint.Text = "Ferme le CSV dans les autres applications, puis réessaie.";
        }
    }

    [STAThread]
    static void Main() {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new Mesurer());
    }
}

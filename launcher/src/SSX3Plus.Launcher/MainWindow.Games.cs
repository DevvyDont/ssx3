// The window's games (round LC1): Settings > Games, one card per game with its disc and the courses made from it (the
// Discs and Track Packs tabs of round L1b), Home's Track Packs panel, the first start's offer and the disc images
// dropped on the window.
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Media;
using Avalonia.Platform.Storage;
using SSX3Plus.Core;
using SSX3Plus.Launcher.Controls;

namespace SSX3Plus.Launcher;

public partial class MainWindow
{
    const string OfferBodyText = "SSX3+ can add 20 courses from SSX Tricky and SSX (2000), made on this PC from your own "
                                 + "discs. Beside your SSX 3 disc image:";
    const string OfferNoteText = "About 1.3 GB and a few minutes. You can play meanwhile: the rest are added next time.";

    bool _advanced;

    void WireGames()
    {
        PacksButton.Click += (_, _) => ShowScreen(Screen.Settings, SettingsTab.Games);
        FinishButton.Click += (_, _) => _a.FinishNextTime();
        CardSsx3.MainClick += _ => _a.ChooseDisc("iso");
        CardSsx3.ChangeClick += () => _a.ChooseDisc("iso");
        foreach (var (card, def) in new[] { (CardTricky, PackDef.Tricky), (CardOg, PackDef.Og) }) {
            card.MainClick += act => {
                if (act == CardAction.ChooseDisc)
                    _a.ChooseDisc(def.Id);
                else if (act == CardAction.Add)
                    _a.PackAction(def, PackDo.Convert);
            };
            card.FinishClick += () => _a.FinishNextTime();
            card.ChangeClick += () => _a.ChooseDisc(def.Id);
            card.RemoveClick += () => Ask(Notice.ConfirmRemove(def));
        }
        FindDiscs.Click += (_, _) => _a.SearchDiscs();
        AdvancedButton.Click += (_, _) => {
            _advanced = !_advanced;
            Refresh();
            if (_advanced) {
                UpdateLayout();
                SettingsScroll.ScrollToEnd();       // (it is the page's last)
            }
        };
        PicturesButton.Click += (_, _) => _a.MakePictures();
        PacksFolderOpen.Click += (_, _) => _a.OpenFolder(_m.PacksDir);
        OfferAdd.Click += (_, _) => _a.FirstRunAnswer(true);
        OfferLater.Click += (_, _) => _a.FirstRunAnswer(false);
        OfferChoose.Click += (_, _) => {
            _a.FirstRunAnswer(false);
            ShowScreen(Screen.Settings, SettingsTab.Games);
        };
        DragDrop.SetAllowDrop(this, true);
        AddHandler(DragDrop.DragEnterEvent, OnDrag);
        AddHandler(DragDrop.DragOverEvent, OnDrag);
        AddHandler(DragDrop.DragLeaveEvent, (_, _) => DropHint.IsVisible = false);
        AddHandler(DragDrop.DropEvent, OnDrop);
    }

    void RefreshGames()
    {
        var pk = _m.Packs;
        var d = _m.Discs;
        RefreshPacksPanel(pk);

        // Settings > Games
        CardSsx3.Show(Ssx3Card(d), Brush);
        CardTricky.Show(PackCard(PackDef.Tricky), Brush);
        CardOg.Show(PackCard(PackDef.Og), Brush);
        CardTricky.IsVisible = CardOg.IsVisible = pk.Available;
        bool pictures = pk.Job == PackJobKind.Pictures && !_m.GameRunning;      // (a minute; the cards wait for it)
        string message = _m.GameRunning ? "Close SSX 3 to change the games here."
            : pictures ? $"{pk.JobHead}: {pk.JobBody}" : pk.Message;
        GamesMessage.Text = message;
        GamesMessage.IsVisible = message.Length > 0;
        GamesMessage.Foreground = _m.GameRunning || pictures ? Brush("Warn") : pk.MessageBad ? Brush("Bad") : Brush("Lime");
        FindDiscs.Content = d.Searching ? "Looking..." : "Find my discs";
        FindDiscs.IsEnabled = !d.Searching && !pk.Busy && !_m.GameRunning && d.Iso.Length > 0 && !d.IsoGone;
        FindText.Text = d.Iso.Length > 0 && !d.IsoGone
            ? "Looks in your SSX 3 disc image's folder. Or drop a disc image on this window."
            : "Choose SSX 3's disc image first, or drop it on this window.";
        AdvancedPanel.IsVisible = _advanced;
        AdvancedMark.RenderTransform = _advanced ? new RotateTransform(180) : null;
        PicturesValue.Text = pk.Job == PackJobKind.Pictures ? pk.JobBody
            : pk.Pictures.Length > 0 ? pk.Pictures : "One per course, for the game's Track Packs menu";
        PicturesButton.Content = pk.Job == PackJobKind.Pictures ? "Making..." : "Make now";
        PicturesButton.IsEnabled = !pk.Busy && !_m.GameRunning && pk.Packs.Any(r => r.Have > 0);
        PacksFolderValue.Text = _m.PacksDir;

        // the first start's offer
        OfferLayer.IsVisible = _m.FirstRun && _m.Notice is null && CurrentScreen == Screen.Home && !_signInShown;
        OfferBody.Text = OfferBodyText;
        OfferNote.Text = OfferNoteText;
        bool any = false;
        foreach (var (def, dot, text) in new[] { (PackDef.Tricky, OfferDotTricky, OfferTricky),
                                                 (PackDef.Og, OfferDotOg, OfferOg) }) {
            var f = d.Of(def);
            any |= f?.Path is not null;
            (dot.Fill, text.Text) = f?.Path is { } path
                ? (Brush("Lime"), $"{def.Name}: {def.Courses} courses ({FileOf(path)})")
                : d.Searching ? (Brush("Muted"), $"{def.Name}: looking...")
                : (Brush("Muted"), $"{def.Name}: disc not found");
        }
        OfferAdd.IsEnabled = any && !d.Searching;
    }

    static string FileOf(string path) => path[(path.LastIndexOfAny(['\\', '/']) + 1)..];

    // Home's Track Packs panel: each pack's state, or the work running; Manage opens Settings > Games
    void RefreshPacksPanel(PacksView pk)
    {
        PacksPanel.IsVisible = pk.Available;
        bool job = pk.Job != PackJobKind.None;
        PacksJob.IsVisible = job;
        PacksLines.IsVisible = !job;
        PacksJobHead.Text = pk.JobHead;
        PacksJobBody.Text = pk.JobBody;
        PacksJobBody.IsVisible = pk.JobBody.Length > 0;
        PacksBar.IsVisible = pk.Progress is not null;
        PacksFill.Value = pk.Progress ?? 0;
        foreach (var (def, dot, line) in new[] { (PackDef.Tricky, PackDotTricky, PackLineTricky),
                                                 (PackDef.Og, PackDotOg, PackLineOg) }) {
            var r = pk.Row(def);
            (dot.Fill, line.Text) = r is null ? (Brush("Muted"), def.Name)
                : r.State switch {
                    PackState.Ready => (Brush("Lime"), $"{def.Name}: {r.Have} courses ready"),
                    PackState.Partial => (Brush("Warn"), $"{def.Name}: {r.Have} of {def.Courses} courses ready"),
                    PackState.NeedsUpdate => (Brush("Warn"), $"{def.Name}: update available"),
                    _ => (Brush("Muted"), $"{def.Name}: not added"),
                };
        }
        PacksNote.Text = job ? "" : pk.Message.Length > 0 ? pk.Message
            : pk.Packs.All(r => r.State == PackState.NotAdded)
                ? "20 courses from your own SSX Tricky and SSX (2000) discs." : "";
        PacksNote.Foreground = pk.Message.Length == 0 ? Brush("Muted") : pk.MessageBad ? Brush("Bad") : Brush("Soft");
        PacksNote.IsVisible = PacksNote.Text.Length > 0;
        FinishButton.IsVisible = pk.Job == PackJobKind.Converting;
    }

    CardView Ssx3Card(DiscsView d)
    {
        bool there = d.Iso.Length > 0 && !d.IsoGone;
        return new CardView("SSX 3", there ? "Lime" : d.IsoGone ? "Bad" : "Warn",
                            there ? "Disc image set" : d.IsoGone ? "Disc image not found" : "No disc image yet",
                            d.Iso.Length > 0 ? FileOf(d.Iso) : "", d.Iso, there ? "" : "Choose disc",
                            there ? CardAction.None : CardAction.ChooseDisc, Change: there, Remove: false, Finish: false,
                            null, !_m.GameRunning && _m.Packs.Job != PackJobKind.Converting);
    }

    // A pack's card: one line for its state, and the button that state needs (the round's brief; DESIGN.md 4.5)
    CardView PackCard(PackDef p)
    {
        var pk = _m.Packs;
        var r = pk.Row(p);
        var f = _m.Discs.Of(p);
        bool disc = f?.Path is not null;
        var v = new CardView(p.Name, "Muted", "", disc ? FileOf(f!.Path!) : "", f?.Path ?? "", "", CardAction.None,
                             Change: disc, Remove: r is { Have: > 0 }, Finish: false, null,
                             !pk.Busy && !_m.GameRunning && !_m.Discs.Searching);
        if (r is null)
            return v;
        string gone = f?.Gone == true ? "Its disc image isn't where it was" : "Disc not found";
        bool update = r.State == PackState.NeedsUpdate;
        if (r.Job == PackJob.Converting)
            return v with { DotBrush = "Orange", Change = false, Remove = false, Finish = true,
                            Progress = pk.Progress ?? 0,
                            Status = (update ? "Updating..." : "Adding...")
                                     + (pk.JobAt > 0 ? $" {pk.JobAt} of {pk.JobOf}" : "")
                                     + (pk.JobCourse.Length > 0 ? $": {pk.JobCourse}" : "") };
        if (r.Job == PackJob.Waiting)
            return v with { DotBrush = "Orange", Change = false, Remove = false,
                            Status = update ? "Waiting to update" : "Waiting to be added" };
        v = r.State switch {
            PackState.Ready => v with { DotBrush = "Lime", Status = $"{r.Have} courses ready ({r.Megabytes} MB)" },
            PackState.Partial => v with { DotBrush = "Warn", Status = $"{r.Have} of {p.Courses} courses ready",
                                          Main = "Add the rest", Action = CardAction.Add },
            PackState.NeedsUpdate => v with { DotBrush = "Warn", Status = "Update available", Main = "Update",
                                              Action = CardAction.Add },
            _ => v with { DotBrush = "Soft", Main = "Add", Action = CardAction.Add,
                          Status = $"Ready to add: {p.Courses} courses, about {p.ApproxMb} MB, {p.ApproxMinutes} minutes" },
        };
        if (r.Held)                                 // another game reads it: its button stays, to try again
            v = v with { DotBrush = "Warn", Status = "In use by SSX 3: close it, then try again" };
        if (disc)
            return v;
        // no disc: the courses there stay as they are; anything else needs the disc first
        v = v with { Disc = gone };
        return r.State switch {
            PackState.Ready => v with { Main = "", Action = CardAction.None, Change = true },
            PackState.NotAdded => v with { DotBrush = "Muted", Disc = "", Main = "Choose disc",
                                           Status = _m.Discs.Searching ? "Looking for the disc..." : gone,
                                           Action = CardAction.ChooseDisc },
            _ => v with { Main = "Choose disc", Action = CardAction.ChooseDisc },
        };
    }

    void OnDrag(object? sender, DragEventArgs e)
    {
        bool files = e.DataTransfer.TryGetFiles() is { Length: 1 };
        bool ok = files && !_m.GameRunning && CurrentScreen != Screen.AlreadyOpen;
        e.DragEffects = ok ? DragDropEffects.Copy : DragDropEffects.None;
        DropHint.IsVisible = ok;
    }

    void OnDrop(object? sender, DragEventArgs e)
    {
        DropHint.IsVisible = false;
        if (e.DataTransfer.TryGetFiles() is [var item] && item.TryGetLocalPath() is { } path)
            Dropped(path);
    }

    /// <summary>A file dropped on the window: Settings > Games, where its card shows what it was.</summary>
    internal void Dropped(string path)
    {
        if (_m.GameRunning || CurrentScreen == Screen.AlreadyOpen)
            return;
        if (_m.FirstRun)
            _a.FirstRunAnswer(false);
        ShowScreen(Screen.Settings, SettingsTab.Games);
        _a.DropDisc(path);
    }
}

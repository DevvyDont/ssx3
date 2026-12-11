using Bunit;
using Microsoft.AspNetCore.Components;
using Ssx3Web.Components.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>Round WB0 (WEB.md 6.5, 8): each Hub component renders its states.</summary>
public sealed class HubComponentTests : HubTestContext
{
    [Fact]
    public void Panel_with_a_title_is_a_region_named_by_it()
    {
        var cut = Render<HubPanel>(p => p.Add(x => x.Title, "Online now").Add(x => x.Cut, HubCut.M));
        var section = cut.Find("section.hub-panel.hub-cut-m");
        var h2 = cut.Find("h2.hub-title");
        Assert.Equal("Online now", h2.TextContent);
        Assert.Equal(h2.Id, section.GetAttribute("aria-labelledby"));
    }

    [Fact]
    public void Panel_without_a_title_is_a_plain_box()
    {
        var cut = Render<HubPanel>(p => p.AddChildContent("<p>x</p>"));
        Assert.Empty(cut.FindAll("section"));
        Assert.Single(cut.FindAll("div.hub-panel.hub-cut-l"));
    }

    [Fact]
    public void Plate_is_the_page_heading()
    {
        var cut = Render<HubPlate>(p => p.AddChildContent("Online"));
        Assert.Equal("Online", cut.Find("h1.hub-plate").TextContent);
    }

    [Fact]
    public void Button_is_a_button_or_a_link()
    {
        var button = Render<HubButton>(p => p.AddChildContent("Find a race"));
        var b = button.Find("button.hub-btn.hub-btn--primary.hub-focusable");
        Assert.Equal("button", b.GetAttribute("type"));

        var link = Render<HubButton>(p => p.Add(x => x.Href, "/leaderboards").Add(x => x.Kind, HubButtonKind.Secondary)
            .AddChildContent("Leaderboards"));
        Assert.Equal("/leaderboards", link.Find("a.hub-btn.hub-btn--secondary").GetAttribute("href"));
    }

    [Fact]
    public void Button_states_disabled_and_focus()
    {
        var cut = Render<HubButton>(p => p.Add(x => x.Disabled, true).Add(x => x.ShowFocus, true).AddChildContent("x"));
        var b = cut.Find("button");
        Assert.True(b.HasAttribute("disabled"));
        Assert.Contains("hub-focus", b.ClassList);
    }

    [Theory]
    [InlineData(HubBadgeKind.You, "hub-badge--you", "You")]
    [InlineData(HubBadgeKind.Host, "hub-badge--host", "Host")]
    [InlineData(HubBadgeKind.Ai, "hub-badge--ai", "AI")]
    [InlineData(HubBadgeKind.Auto, "hub-badge--auto", "Auto")]
    [InlineData(HubBadgeKind.Now, "hub-badge--now", "Now")]
    public void Badge_kinds(HubBadgeKind kind, string css, string text)
    {
        var badge = Render<HubBadge>(p => p.Add(x => x.Kind, kind)).Find("span.hub-badge");
        Assert.Contains(css, badge.ClassList);
        Assert.Equal(text, badge.TextContent);
    }

    [Fact]
    public void Badge_takes_other_text() =>
        Assert.Equal("New best", Render<HubBadge>(p => p.Add(x => x.Text, "New best")).Find("span").TextContent);

    [Theory]
    [InlineData(null, "No level yet")]
    [InlineData(7, "Level 7")]
    public void Level_hexagon_is_labelled(int? value, string label)
    {
        var hex = Render<LevelHex>(p => p.Add(x => x.Value, value));
        Assert.Equal(label, hex.Find("[role=img]").GetAttribute("aria-label"));
    }

    [Fact]
    public void Slot_bar_is_coloured_and_hidden()
    {
        var bar = Render<SlotBar>(p => p.Add(x => x.Slot, 4)).Find("span");
        Assert.Contains("hub-slot-4", bar.ClassList);
        Assert.Equal("true", bar.GetAttribute("aria-hidden"));
    }

    [Theory]
    [InlineData(0)]
    [InlineData(7)]
    public void Slot_bar_rejects_slots_outside_1_to_6(int slot) =>
        Assert.Throws<ArgumentOutOfRangeException>(() => Render<SlotBar>(p => p.Add(x => x.Slot, slot)));

    [Fact]
    public void Your_row_has_the_wash_and_its_badges()
    {
        var cut = Render<HubRow>(p => p.Add(x => x.Place, 2).Add(x => x.Slot, 1).Add(x => x.Name, "FreshTracks")
            .Add(x => x.Detail, "Zoe").Add(x => x.IsYou, true).Add(x => x.Value, "+0:01.37")
            .Add(x => x.ValueClass, "hub-gap").Add(x => x.Badges, "<span class=\"hub-badge\">You</span>"));
        Assert.Contains("hub-row--you", cut.Find("li").ClassList);
        Assert.Equal("Place 2", cut.Find(".hub-place").TextContent);
        Assert.Contains("hub-place--2", cut.Find(".hub-place").ClassList);
        Assert.Equal("+0:01.37", cut.Find(".hub-row__value.hub-gap").TextContent);
        Assert.Single(cut.FindAll(".hub-row__badges .hub-badge"));
    }

    [Fact]
    public void Row_with_a_link_is_focusable_and_an_open_slot_says_so()
    {
        var linked = Render<HubRow>(p => p.Add(x => x.Name, "snowcat").Add(x => x.Href, "/riders/snowcat"));
        Assert.Equal("/riders/snowcat", linked.Find("li > a.hub-row__link.hub-focusable").GetAttribute("href"));

        var open = Render<HubRow>(p => p.Add(x => x.IsOpen, true).Add(x => x.Slot, 6));
        Assert.Contains("hub-row--open", open.Find("li").ClassList);
        Assert.Equal("Open slot", open.Find(".hub-row__name").TextContent);
    }

    [Fact]
    public void Rider_card_marks_you_and_names_the_slot()
    {
        var cut = Render<RiderCard>(p => p.Add(x => x.StartNumber, 1).Add(x => x.Slot, 3).Add(x => x.Name, "snowcat")
            .Add(x => x.Character, "Psymon").Add(x => x.IsYou, true));
        var card = cut.Find("article");
        Assert.Contains("hub-ridercard--you", card.ClassList);
        Assert.Contains("hub-slot-3", card.ClassList);
        Assert.Equal("snowcat", card.GetAttribute("aria-label"));
        Assert.Equal("Start number 1", cut.Find(".hub-ridercard__strip").TextContent);
    }

    [Fact]
    public void Track_card_links_with_a_decorative_picture_and_a_badge()
    {
        var cut = Render<TrackCard>(p => p.Add(x => x.Name, "Snow Jam").Add(x => x.Type, "Race")
            .Add(x => x.Peak, "Peak 1").Add(x => x.Badge, "Record").Add(x => x.Href, "/tracks/snow-jam"));
        Assert.Equal("/tracks/snow-jam", cut.Find("a.hub-trackcard__link").GetAttribute("href"));
        Assert.Equal("", cut.Find("img").GetAttribute("alt"));
        Assert.Equal("Record", cut.Find(".hub-badge--now").TextContent);
    }

    [Fact]
    public void Tabs_mark_the_current_one()
    {
        var cut = Render<HubTabs>(p => p.Add(x => x.Label, "Game")
            .Add(x => x.Tabs, [new HubTab("SSX 3", "/a", Active: true), new HubTab("SSX Tricky", "/b")]));
        Assert.Equal("Game", cut.Find("nav").GetAttribute("aria-label"));
        var links = cut.FindAll("a.hub-tab");
        Assert.Equal("page", links[0].GetAttribute("aria-current"));
        Assert.False(links[1].HasAttribute("aria-current"));
    }

    [Theory]
    [InlineData(HubTone.Normal, "hub-dialog--normal")]
    [InlineData(HubTone.Network, "hub-dialog--network")]
    [InlineData(HubTone.Error, "hub-dialog--error")]
    public void Dialog_preview_is_named_by_its_title(HubTone tone, string css)
    {
        var cut = Render<HubDialog>(p => p.Add(x => x.Preview, true).Add(x => x.Title, "End the race?")
            .Add(x => x.Tone, tone).AddChildContent("<p>body</p>").Add(x => x.Actions, "<button>OK</button>"));
        var box = cut.Find("div.hub-dialog--preview");
        Assert.Contains(css, box.ClassList);
        Assert.Equal(cut.Find("h2").Id, box.GetAttribute("aria-labelledby"));
        Assert.Single(cut.FindAll(".hub-dialog__actions button"));
    }

    [Fact]
    public void Dialog_is_a_native_dialog_until_opened()
    {
        var cut = Render<HubDialog>(p => p.Add(x => x.Title, "End the race?"));
        var dialog = cut.Find("dialog.hub-dialog");
        Assert.False(dialog.HasAttribute("open"));
        Assert.Equal(cut.Find("h2").Id, dialog.GetAttribute("aria-labelledby"));
    }

    [Fact]
    public void Sheet_has_a_close_button()
    {
        var cut = Render<HubSheet>(p => p.Add(x => x.Preview, true).Add(x => x.Title, "snowcat"));
        Assert.Equal("Close", cut.Find(".hub-sheet__head button").TextContent);
    }

    [Fact]
    public void Live_toast_keeps_an_empty_status_region()
    {
        var empty = Render<HubToast>();
        Assert.Equal("status", empty.Find(".hub-toast-region").GetAttribute("role"));
        Assert.Empty(empty.FindAll(".hub-toast"));

        var shown = Render<HubToast>(p => p.Add(x => x.Message, "Race ended").Add(x => x.Tone, HubTone.Error));
        Assert.Contains("hub-toast--error", shown.Find(".hub-toast").ClassList);
    }

    [Theory]
    [InlineData(0, 0, "Connection: none")]
    [InlineData(3, 3, "Connection: good")]
    [InlineData(4, 4, "Connection: excellent")]
    public void Ping_bars_light_and_say_the_level(int level, int lit, string label)
    {
        var cut = Render<PingBars>(p => p.Add(x => x.Level, level));
        Assert.Equal(lit, cut.FindAll(".hub-ping__bar--on").Count);
        Assert.Equal(label, cut.Find(".hub-ping").GetAttribute("aria-label"));
    }

    [Fact]
    public void Code_cells_read_as_one_string_and_keep_their_groups()
    {
        var cut = Render<CodeCells>(p => p.Add(x => x.Code, "K7QX2M9D"));
        Assert.Equal(8, cut.FindAll(".hub-code__group[aria-hidden=true] .hub-code__cell").Count);
        Assert.Equal("K7QX2M9D", cut.Find(".hub-visually-hidden").TextContent);

        // Round WB3b: an invite, as the hub makes them: two groups of five.
        var invite = Render<CodeCells>(p => p.Add(x => x.Code, "ABCDE-FGHJK"));
        Assert.Equal(["ABCDE", "FGHJK"], invite.FindAll(".hub-code__group").Select(g => g.TextContent.Replace(" ", "",
            StringComparison.Ordinal).Replace("\n", "", StringComparison.Ordinal)));
        Assert.Equal("ABCDE-FGHJK", invite.Find(".hub-visually-hidden").TextContent);

        foreach (var bad in new[] { "ABC", "ABCDE--FGHJK", "ABCDE FGHJK", "-ABCDE", "ABCDEFGHJKMNPQRST" })
        {
            Assert.Throws<ArgumentOutOfRangeException>(() => Render<CodeCells>(p => p.Add(x => x.Code, bad)));
        }
    }

    [Theory]
    [InlineData(HubChipTone.Good, "hub-chip--good")]
    [InlineData(HubChipTone.Warn, "hub-chip--warn")]
    [InlineData(HubChipTone.Bad, "hub-chip--bad")]
    [InlineData(HubChipTone.Plain, "hub-chip--plain")]
    public void Chip_says_its_state_in_words(HubChipTone tone, string css)
    {
        var cut = Render<HubChip>(p => p.Add(c => c.Tone, tone).AddChildContent("Online"));
        var chip = cut.Find(".hub-chip");
        Assert.Contains(css, chip.ClassList);
        Assert.Equal("Online", chip.TextContent);
    }

    [Fact]
    public void Spinner_and_pips_are_labelled()
    {
        Assert.Equal("Loading", Render<HubSpinner>().Find("svg").GetAttribute("aria-label"));
        Assert.Equal("Searching", Render<Pips>().Find(".hub-pips").GetAttribute("aria-label"));
    }
}

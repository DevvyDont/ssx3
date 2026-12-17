using Ssx3Web.Components.Site;
using Ssx3Web.Hub;
using Xunit;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB5b (WEB.md 6.8): the tracks in words: slugs and illustrations, the catalogue grouped by course. Round WT
/// (WEB.md 6.18): the track pages are gone; their old addresses lead to the course's tile on the leaderboards.
/// </summary>
public sealed class TracksTests
{
    private const string BoardsJson = """
        {"epoch":"alpha","epochs":[{"id":"alpha","label":"Alpha","started_at":"2026-12-10T15:00:00Z","ended_at":null,"current":true}],
         "boards":[
          {"id":"race-ara1","game":"ssx3","pack":-1,"location":0,"code":"ARA1","type":"race","peak":1,"event":"race",
           "event_name":"Race","format":"","title":"Snow Jam","name":"Snow Jam - Race","kind":"time_ms","better":"lower",
           "entries":30,"updated_at":"2026-12-10T15:20:31Z"},
          {"id":"bigair-aba1","game":"ssx3","pack":-1,"location":8,"code":"ABA1","type":"bigair","peak":1,"event":"bigair",
           "event_name":"Big Air","format":"jam","title":"Crow's Nest","name":"Crow's Nest - Big Air","kind":"score",
           "better":"higher","entries":0,"updated_at":null},
          {"id":"race-bca1","game":"ssx3","pack":-1,"location":14,"code":"BCA1","type":"backcountry","peak":1,
           "event":"race","event_name":"Race","format":"","title":"Happiness","name":"Happiness - Race","kind":"time_ms",
           "better":"lower","entries":0,"updated_at":null},
          {"id":"bcjam-bca1","game":"ssx3","pack":-1,"location":14,"code":"BCA1","type":"backcountry","peak":1,
           "event":"bcjam","event_name":"Backcountry Jam","format":"jam","title":"Happiness",
           "name":"Happiness - Backcountry Jam","kind":"score","better":"higher","entries":0,"updated_at":null},
          {"id":"peakrace-bca1","game":"ssx3","pack":-1,"location":14,"code":"BCA1","type":"marathon","peak":1,
           "event":"peakrace","event_name":"Peak Race","format":"","title":"Peak 1","name":"Peak 1 Race",
           "kind":"time_ms","better":"lower","entries":0,"updated_at":null}]}
        """;

    [Fact]
    public void Slugs_and_illustrations_follow_the_titles()
    {
        Assert.Equal("crows-nest", TrackText.Slug("Crow's Nest"));
        Assert.Equal("r-and-b", TrackText.Slug("R&B"));
        Assert.Equal("much-2-much", TrackText.Slug("Much-2-Much"));
        Assert.Equal("all-peak", TrackText.Slug("All Peak"));
        Assert.True(TrackText.IsSlug("snow-jam"));
        Assert.False(TrackText.IsSlug("Snow-Jam"));
        Assert.False(TrackText.IsSlug("../x"));
        Assert.Equal("art/tracks/snow-jam.svg", TrackText.Art("snow-jam"));
        Assert.Equal("art/tracks/generic.svg", TrackText.Art("a-pack-track"));
    }

    [Theory]
    [InlineData(null, "snow-jam", "leaderboards#tile-ssx3-snow-jam")]
    [InlineData(null, "peak-1", "leaderboards#tile-ssx3-peak-1")]
    [InlineData(null, "no-such-track", "leaderboards")]                 // not one of SSX 3's courses
    [InlineData(null, "Snow Jam", "leaderboards")]                      // not a slug
    [InlineData("tricky", "garibaldi", "leaderboards?game=tricky#tile-tricky-garibaldi")]
    [InlineData("ssx-2000", "snow-dream", "leaderboards?game=ssx#tile-ssx-snow-dream")]
    [InlineData("tricky", "../x", "leaderboards")]
    [InlineData("ssx", "snow-dream", "leaderboards")]                   // the game key isn't the address's segment
    [InlineData("ssx3", "snow-jam", "leaderboards")]
    [InlineData("on-tour", "garibaldi", "leaderboards")]
    public void An_old_track_address_leads_to_the_courses_tile_or_the_leaderboards(string? pack, string track,
        string expected)
    {
        Assert.Equal(expected, TrackText.OldAddress(pack, track));
    }

    [Fact]
    public void The_catalogue_groups_into_one_track_per_course()
    {
        var boards = System.Text.Json.JsonSerializer.Deserialize(BoardsJson, HubJson.Default.HubBoards)!.Boards;
        var tracks = TrackText.Tracks(boards);
        Assert.Equal(["snow-jam", "crows-nest", "happiness", "peak-1"], tracks.Select(t => t.Slug));
        Assert.Equal(["race-bca1", "bcjam-bca1"], tracks[2].Boards.Select(b => b.Id));   // one course, two boards
    }
}

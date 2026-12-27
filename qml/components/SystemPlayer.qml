import QtQuick 2.6
import Amber.Mpris 1.0
import JellyMusic 1.0

MprisPlayer {
    // Publish only local artwork. Stream URLs contain the session token.
    property CoverLoader artwork: CoverLoader {}
    function refreshArt() {
        var id = player.currentImageId
        if (!id || player.local) artwork.clear()
        else artwork.load(jellyfin.imageUrl(id, 320))
    }
    property Connections listener: Connections {
        target: player
        onCurrentIndexChanged: systemPlayer.refreshArt()
    }
    id: systemPlayer
    Component.onCompleted: refreshArt()
    metaData.artUrl: player.local ? player.currentImageId : artwork.url
    serviceName: "JellyMusic"
    desktopEntry: "harbour-jellymusic"
    identity: "JellyMusic"
    canControl: true
    canPlay: player.currentIndex >= 0
    canPause: canPlay
    canGoPrevious: canPlay
    canGoNext: canPlay
    canSeek: player.duration > 0
    hasShuffle: true
    shuffle: player.shuffle
    hasLoopStatus: true
    loopStatus: player.repeat
    position: player.position
    playbackStatus: player.playing ? Mpris.Playing : canPlay ? Mpris.Paused : Mpris.Stopped
    metaData.trackId: "/org/jellymusic/track/" + player.currentId.replace(/[^A-Za-z0-9_]/g, "_")
    metaData.title: player.currentTitle
    metaData.albumTitle: player.currentAlbum
    metaData.contributingArtist: [player.currentArtist]
    metaData.duration: player.duration
    onPlayPauseRequested: player.togglePlay()
    onPlayRequested: if (!player.playing) player.togglePlay()
    onPauseRequested: if (player.playing) player.togglePlay()
    onStopRequested: player.stop()
    onPreviousRequested: player.previous()
    onNextRequested: player.next()
    onSeekRequested: player.seek(Math.max(0, Math.min(player.duration, player.position + offset)))
    onSetPositionRequested: if (trackId === metaData.trackId) player.seek(position)
    onShuffleRequested: player.setShuffle(shuffle)
    onLoopStatusRequested: player.setRepeat(loopStatus)
}

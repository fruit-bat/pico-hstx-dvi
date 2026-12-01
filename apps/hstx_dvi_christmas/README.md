# Christmas

A Christmas scene on DVI from an RP2350: a big decorated tree standing in the
snow on a moonlit night, with twinkling lights, a shining star and presents
underneath, big six armed snowflakes turning as they fall, and a small herd
of reindeer walking by, each at its own pace, stopping now and then to
graze. Every half a minute to a minute, Father Christmas's sleigh flies
across the sky behind the tree, pulled by four galloping reindeer, leaving
a trail of gold sparkles. A village church and a cottage sit on the hills
behind, their windows lit.

Carols play on a General MIDI synth (such as a SAM2695) on GPIO 8, one after
another, round and round:

- Ding Dong Merrily on High: church organ and bells, then trumpet and choir
- God Rest Ye Merry, Gentlemen: brass band, with timpani
- The Holly and the Ivy: flute, harp and strings, then oboe and glockenspiel
- Hark! the Herald Angels Sing: trumpet and organ, then with the choir
- O Little Town of Bethlehem (Forest Green): voices, strings, harp, then
  clarinet and celesta
- Coventry Carol: recorder, strings and harp, then oboe with voices
- Carol of the Bells (Leontovych's Shchedryk tune): pizzicato strings and
  bells, then choir and glockenspiel
- It Came Upon the Midnight Clear (Noel): clarinet, strings, harp, then horn
  and choir
- While Shepherds Watched (Winchester Old): church organ, then trumpet,
  then choir, with timpani
- Away in a Manger (Cradle Song): music box, strings and harp, then voices
  and celesta
- See Amid the Winter's Snow (Humility): flute, strings and harp, then horn
  and choir
- We Three Kings: oboe and strings, then trumpets, with timpani
- Jingle Bells: clarinet, piano and sleigh bells, then trumpet and
  glockenspiel

![The scene](images/scene.png)

## Controls

| Button       | Does                          |
|--------------|-------------------------------|
| Right, or A  | the next carol                |
| Left         | the carol before              |
| Up, down     | more or less snow (5 levels)  |
| B            | shows the carol's name again  |
| Start (pad)  | music off and on              |

Built with GAME_BUTTONS, the buttons are left, right, up, down, A and B on
GPIOs 2 to 7.

## How it is drawn

The sky, hills, village, tree and presents are worked out once at the start,
into runs of colour for each row (about 8,700), which the renderer writes
straight into the row. Lights, the star, the tinsel, the stars in the sky and
the sparkles on the snow change by changing the colours the runs look up.
The flakes, reindeer and sleigh are sprites over it, drawn as spans; the
scene keeps how far the tree reaches on each row, so the sleigh and its
trail can be cut where the tree is, to go behind it. The reindeer and the
sleigh are drawn at the start from simple shapes (xm_canvas). The snowflakes
are drawn from lines at 8 turns through a sixth of a circle; the reindeer's
legs are worked out for each of 8 steps of the walk.

Built with HSTX_DVI_SPRITE_TIMING, it prints over USB serial how far ahead of
the display the renderer keeps.

## The music

`tools/make_carols.py` writes `src/xm_sound_data.c` and `src/xm_carols.h`
(how many there are). It holds each carol as
its melody, chords and bass, bar by bar, from published hymnbook settings,
works out alto and tenor parts from the chords and arranges each carol for
two times through. Change the script and run it again, rather than the C.

To listen on the PC: `WAV=1 ../common/tools/render_sounds.sh .`

## On the PC

    host/build.sh
    host/build/christmas_host watch 1200 300 frames

Scenarios: `watch`, `skip` (next carol every 5 seconds), `snow` (up and
down), `sleigh` (the sleigh at once). `XM_SLEIGH="1.0,1.8,10"` tries other
sizes of the sleigh and its reindeer, and how far below the driver's hand
the team flies.

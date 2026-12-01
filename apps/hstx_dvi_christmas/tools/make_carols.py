#!/usr/bin/env python3
# Copyright (c) 2024 fruit-bat.
#
# Writes src/xm_sound_data.c, the carols as steps for the games' sequencer
# (common/game/game_seq.h), from the tunes below: each bar's melody, its
# chords and its bass line. The harmony between them, alto and tenor, is
# worked out from the chords, a voice at a time, keeping close to where it
# was and below the tune. Each carol is played through twice, with a few
# changes of instrument the second time, and slows to its last chord.
#
#   tools/make_carols.py
#
# Notes are Name+octave:beats, C4 being middle C (60), R a rest. Chords are
# one a beat, "." holding the one before, or Chord:beats.
#
# The tunes and harmonies are traditional:
#   Ding Dong Merrily on High - Branle de l'Official, harmony after Charles Wood
#   God Rest Ye Merry, Gentlemen - traditional English, Carols Old and New 1918
#   The Holly and the Ivy - Cecil Sharp's tune
#   Hark! the Herald Angels Sing - Mendelssohn, arranged by W. H. Cummings
#   O Little Town of Bethlehem - Forest Green, English Hymnal 1906
#   Coventry Carol - Pageant of the Shearmen and Tailors, 1591
#   Carol of the Bells - Leontovych's Shchedryk, 1916, the tune only
#   It Came Upon the Midnight Clear - Noel, arranged by Arthur Sullivan
#   While Shepherds Watched - Winchester Old, Este's Psalter 1592
#   Away in a Manger - Cradle Song, W. J. Kirkpatrick
#   See Amid the Winter's Snow - Humility, John Goss
#   We Three Kings - J. H. Hopkins
#   Jingle Bells - J. Pierpont

import os
import sys

SEQ_HZ = 120

# General MIDI, from 0
GM = {
    'GLOCKENSPIEL': 9, 'CELESTA': 8, 'TUBULAR_BELLS': 14, 'CHURCH_ORGAN': 19,
    'REED_ORGAN': 20, 'VIOLIN': 40, 'CELLO': 42, 'CONTRABASS': 43,
    'PIZZICATO_STRINGS': 45, 'ORCHESTRAL_HARP': 46, 'TIMPANI': 47,
    'STRING_ENSEMBLE_1': 48, 'STRING_ENSEMBLE_2': 49, 'CHOIR_AAHS': 52,
    'VOICE_OOHS': 53, 'TRUMPET': 56, 'TROMBONE': 57, 'TUBA': 58,
    'FRENCH_HORN': 60, 'BRASS_SECTION': 61, 'OBOE': 68, 'BASSOON': 70,
    'CLARINET': 71, 'FLUTE': 73, 'RECORDER': 74, 'ENGLISH_HORN': 69,
    'MUSIC_BOX': 10, 'VIBRAPHONE': 11, 'PICCOLO': 72, 'PAN_FLUTE': 75,
    'ACOUSTIC_GRAND_PIANO': 0, 'HARPSICHORD': 6, 'ACCORDION': 21,
    'NYLON_GUITAR': 24, 'ACOUSTIC_BASS': 32, 'SOPRANO_SAX': 64,
}
GM_DRUM_CHANNEL = 9
GM_DRUM_TAMBOURINE = 54
GM_DRUM_BASS = 36
GM_DRUM_CLOSED_HI_HAT = 42
CC_MODULATION, CC_PAN, CC_EXPRESSION, CC_REVERB, CC_CHORUS = 1, 10, 11, 91, 93

NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def note(s):
    pc = NAMES[s[0]]
    i = 1
    while i < len(s) and s[i] in '#b':
        pc += 1 if s[i] == '#' else -1
        i += 1
    return 12 * (int(s[i:]) + 1) + pc


def notes(s):
    """'G4:1 R:.5' -> [(midi or None, beats)]"""
    out = []
    for tok in s.split():
        n, d = tok.split(':')
        out.append((None if n == 'R' else note(n), float(d)))
    return out


QUALITIES = [
    ('maj7', [0, 4, 7, 11]), ('m7', [0, 3, 7, 10]), ('7sus4', [0, 5, 7, 10]),
    ('sus4', [0, 5, 7]), ('m', [0, 3, 7]), ('7', [0, 4, 7, 10]), ('', [0, 4, 7]),
]


def chord(s):
    """'D7/A' -> (root pitch class, [pitch classes], bass pitch class)"""
    name, _, slash = s.partition('/')
    root = NAMES[name[0]]
    i = 1
    while i < len(name) and name[i] in '#b':
        root += 1 if name[i] == '#' else -1
        i += 1
    rest = name[i:]
    for q, iv in QUALITIES:
        if rest == q:
            pcs = [(root + v) % 12 for v in iv]
            break
    else:
        raise ValueError('chord ' + s)
    bass = note(slash + '0') % 12 if slash else root % 12
    return root % 12, pcs, bass


def chords(s, beats):
    """'G . C' -> [(chord, beats)], a chord a beat unless given"""
    out = []
    for tok in s.split():
        name, _, d = tok.partition(':')
        d = float(d) if d else 1.0
        if name == '.':
            c, prev = out[-1]
            out[-1] = (c, prev + d)
        else:
            out.append((chord(name), d))
    total = sum(d for _, d in out)
    if abs(total - beats) > 1e-6:
        raise ValueError('chords %s are %g beats, not %g' % (s, total, beats))
    return out


class Bar:
    def __init__(self, mel, ch, bass):
        self.mel = notes(mel)
        self.beats = sum(d for _, d in self.mel)
        self.ch = chords(ch, self.beats)
        self.bass = notes(bass)
        if abs(sum(d for _, d in self.bass) - self.beats) > 1e-6:
            raise ValueError('bass %s is not %g beats' % (bass, self.beats))


def B(mel, ch, bass):
    return Bar(mel, ch, bass)


# ----------------------------------------------------------------------------
# The carols

def ding_dong():
    v = [
        B('G4:1 G4:1 A4:.5 G4:.5 F#4:.5 E4:.5', 'G G/B C Am7', 'G2:1 B2:1 C3:.5 C3:.5 A2:.5 A2:.5'),
        B('D4:3 D4:1', 'D . . G/B', 'D3:3 B2:1'),
        B('E4:1 G4:1 G4:1 F#4:1', 'C C/E Dsus4 D', 'C3:1 E3:1 D3:1 D3:1'),
        B('G4:2 G4:2', 'G . . .', 'G2:2 G2:2'),
    ]
    r = [
        B('D5:1.5 C5:.5 B4:.5 C5:.5 D5:.5 B4:.5', 'G D/F# G G/B', 'G2:1 F#3:1 G3:1 B2:1'),
        B('C5:1.5 B4:.5 A4:.5 B4:.5 C5:.5 A4:.5', 'Am7 Em/B Am/C Am', 'A2:1 B2:1 C3:.5 B2:.5 A2:1'),
        B('B4:1.5 A4:.5 G4:.5 A4:.5 B4:.5 G4:.5', 'G D7 Em Em/G', 'G2:1 D3:1 E3:1 G2:1'),
        B('A4:1.5 G4:.5 F#4:.5 G4:.5 A4:.5 F#4:.5', 'D/F# C/G Am7 D/F#', 'F#2:1 G2:1 A2:.5 G2:.5 F#2:1'),
        B('G4:1.5 F#4:.5 E4:.5 F#4:.5 G4:.5 E4:.5', 'Em Bm C Am7', 'E2:1 B2:1 C3:1 A2:1'),
        B('F#4:1.5 E4:.5 D4:1 D4:1', 'D Em D/F# G', 'D2:1 E2:1 F#2:1 G2:1'),
        B('E4:1 G4:1 G4:1 F#4:1', 'C C/E Dsus4 D', 'C2:1 E2:1 D2:1 D2:1'),
        B('G4:2 G4:2', 'G . . .', 'G2:2 G2:2'),
    ]
    return dict(
        name='ding_dong', title='DING DONG MERRILY ON HIGH', q=50, transpose=3,
        passes=[v + v + r, v + v + r + r],
        lead=['CHURCH_ORGAN', 'TRUMPET'], lead2=[None, 'CHOIR_AAHS'],
        alto='CHURCH_ORGAN', tenor='CHURCH_ORGAN', bass='CHURCH_ORGAN', bass_down=False,
        extra='bells',
    )


def god_rest():
    p = B('E4:1', 'Em', 'E3:1')
    a1 = B('E4:1 B4:1 B4:1 A4:1', 'Em Em B/D# B7', 'E3:1 E3:1 D#3:1 B2:1')
    a2 = B('G4:1 F#4:1 E4:1 D4:1', 'Em Bm C G', 'E3:1 B2:1 C3:1 G2:1')
    a3 = B('E4:1 F#4:1 G4:1 A4:1', 'C B Em Am/C', 'C3:1 B2:1 E3:1 C3:1')
    bars = [
        a1, a2, a3,
        B('B4:3 E4:1', 'B . . Em', 'B2:3 E3:1'),
        a1, a2, a3,
        B('B4:2 R:1 B4:1', 'B . . Em', 'B2:2 R:1 E3:1'),
        B('C5:1 A4:1 B4:1 C5:1', 'Am D/F# G C/E', 'A2:1 F#2:1 G2:1 E2:1'),
        B('D5:1 E5:1 B4:1 A4:1', 'G7/B C G B7', 'B2:1 C3:1 G2:1 B2:1'),
        B('G4:1 E4:1 F#4:1 G4:1', 'Em A7/E D G/B', 'E3:1 E3:1 D3:1 B2:1'),
        B('A4:2 G4:1 A4:1', 'D D7 Em D/F#', 'D3:2 E3:1 F#3:1'),
        B('B4:2 C5:1 B4:1', 'G . C G', 'G3:2 C3:1 G2:1'),
        B('B4:1 A4:1 G4:1 F#4:1', 'G D7/A Em/B B', 'G2:1 A2:1 B2:1 B2:1'),
        B('E4:2 G4:.5 F#4:.5 E4:1', 'Em . Em A7/E', 'E3:2 E3:.5 E3:.5 E3:1'),
        B('A4:2 G4:1 A4:1', 'D D7/C Em7/B D7/A', 'D3:1 C3:1 B2:1 A2:1'),
        B('B4:1 C5:1 D5:1 E5:1', 'G C/E G/B C', 'G2:1 E3:1 B2:1 C3:1'),
        B('B4:1 A4:1 G4:1 F#4:1', 'G D7/A Em/B B', 'G2:1 A2:1 B2:1 B2:1'),
        B('E4:3', 'Em . .', 'E3:3'),
    ]
    return dict(
        name='god_rest', title='GOD REST YE MERRY, GENTLEMEN', q=56, transpose=0, pickup=p,
        passes=[bars, bars],
        lead=['TRUMPET', 'TRUMPET'], lead2=[None, 'BRASS_SECTION'],
        alto='FRENCH_HORN', tenor='TROMBONE', bass='TUBA', bass_down=False,
        extra='timpani',
    )


def holly():
    p = B('G4:1', 'G', 'G2:1')
    a = B('G4:.5 G4:.5 G4:1 E5:1', 'G . C', 'G2:2 C3:1')
    d = B('D5:2 D5:.5 C5:.5', 'D . D7', 'D3:2 D2:1')
    c6 = B('E4:.5 E4:.5 D4:1 G4:.5 A4:.5', 'C G/B Em', 'C3:1 B2:1 E2:1')
    c7 = B('B4:.5 C5:.5 B4:1 A4:1', 'C G/D D7', 'C3:1 D3:1 D2:1')
    bars = [
        a, B('D5:1 B4:1.5 G4:.5', 'G . .', 'G2:2 B2:1'), a, d,
        B('B4:.5 A4:.5 G4:1 B4:.5 B4:.5', 'G . .', 'G2:2 B2:1'), c6, c7,
        B('G4:2 R:.5 G4:.5', 'G . .', 'G2:3'),
        a, B('D5:1 B4:1 G4:.5 G4:.5', 'G . .', 'G2:2 B2:1'), a, d,
        B('B4:.5 A4:.5 G4:1 B4:1', 'G . .', 'G2:2 B2:1'), c6, c7,
        B('G4:2', 'G .', 'G2:2'),
    ]
    return dict(
        name='holly', title='THE HOLLY AND THE IVY', q=64, transpose=0, pickup=p,
        passes=[bars, bars],
        lead=['FLUTE', 'OBOE'], lead2=[None, 'GLOCKENSPIEL'],
        alto='STRING_ENSEMBLE_1', tenor='STRING_ENSEMBLE_1', bass='CELLO', bass_down=False,
        extra='harp',
    )


def hark():
    b1 = B('C4:1 F4:1 F4:1.5 E4:.5', 'F F F C', 'F3:1 F3:1 F3:1 C3:1')
    b9 = B('C5:1 C5:1 C5:1 F4:1', 'C C C F/A', 'C3:1 C3:1 C3:1 A2:1')
    b10 = B('Bb4:1 A4:1 A4:1 G4:1', 'C7/E F F/C C', 'E3:1 F3:1 C3:2')
    bars = [
        b1,
        B('F4:1 A4:1 A4:1 G4:1', 'F/A F F/C C', 'A2:1 F2:1 C3:2'),
        B('C5:1 C5:1 C5:1.5 Bb4:.5', 'F/A Am Bb Gm/Bb', 'A2:1 A2:1 Bb2:1 Bb2:1'),
        B('A4:1 G4:1 A4:2', 'F/C C F .', 'C3:1 C3:1 F2:2'),
        b1,
        B('F4:1 A4:1 A4:1 G4:1', 'Dm F/C G7/B G7', 'D3:1 C3:1 B2:1.5 G2:.5'),
        B('C5:1 G4:1 G4:1.5 E4:.5', 'Am G/B C C/E', 'A2:1 B2:1 C3:1 E3:1'),
        B('E4:1 D4:1 C4:2', 'F G7 C .', 'F2:1 G2:1 C3:2'),
        b9, b10, b9, b10,
        B('D5:1 D5:1 D5:1 C5:1', 'Bb Bb Bb Bbmaj7', 'Bb2:1 Bb2:1 Bb2:1 Bb2:1'),
        B('Bb4:1 A4:1 Bb4:2', 'Gm/Bb D Gm .', 'Bb2:1 D3:1 G2:2'),
        B('G4:1 A4:.5 Bb4:.5 C5:1.5 F4:.5', 'C7/Bb C7/Bb F/A F', 'Bb2:1 Bb2:1 A2:1 F2:1'),
        B('F4:1 G4:1 A4:2', 'F/C C7 F .', 'C3:1 C3:1 F2:2'),
        B('D5:1.5 D5:.5 D5:1 C5:1', 'Bb Bb Bb F/A', 'Bb2:1 Bb2:1 Bb2:1 A2:1'),
        B('Bb4:1 A4:1 Bb4:2', 'Gm D/F# Gm Gm/F', 'G2:1 F#2:1 G2:1 F2:1'),
        B('G4:1 A4:.5 Bb4:.5 C5:1.5 F4:.5', 'C/E C7/Bb F/A F', 'E2:1 Bb2:1 A2:1 F2:1'),
        B('F4:1 G4:1 F4:2', 'F/C C7 F .', 'C3:1 C3:1 F2:2'),
    ]
    return dict(
        name='hark', title='HARK! THE HERALD ANGELS SING', q=64, transpose=0,
        passes=[bars, bars],
        lead=['TRUMPET', 'TRUMPET'], lead2=[None, 'CHOIR_AAHS'],
        alto='CHURCH_ORGAN', tenor='CHURCH_ORGAN', bass='CHURCH_ORGAN', bass_down=False,
        extra='timpani',
    )


def bethlehem():
    p = B('C4:1', 'C/E', 'E3:1')
    b1 = B('F4:1 F4:1 F4:1 G4:1', 'F Bb F/A Gm7', 'F3:1 Bb2:1 A2:1 G2:1')
    b2 = B('A4:.5 G4:.5 A4:.5 Bb4:.5 C5:1 A4:1', 'F Dm C Dm', 'F2:1 D3:1 C3:1 D3:1')
    b3 = B('Bb4:1 A4:.5 F4:.5 G4:1 G4:1', 'Gm F/A Bb C7', 'G2:1 A2:1 Bb2:1 C3:1')
    bars = [
        b1, b2, b3,
        B('F4:3 C4:1', 'F . . C/E', 'F2:3 E2:1'),
        b1, b2, b3,
        B('F4:3 F4:.5 A4:.5', 'F . . Dm', 'F2:3 D3:1'),
        B('C5:1.5 D5:.5 C5:.5 Bb4:.5 A4:.5 G4:.5', 'Am:1.5 Bb:.5 C:1 Dm7:.5 C/E:.5', 'A2:1.5 Bb2:.5 C3:1 D3:.5 E3:.5'),
        B('F4:.5 G4:.5 A4:.5 Bb4:.5 C5:1 C4:1', 'F Dm C C7/Bb', 'F3:1 D3:1 C3:1 C3:.5 Bb2:.5'),
        B('F4:1 A4:1 G4:1 F4:1', 'F/A F Gm/Bb Dm', 'A2:1 F2:1 Bb2:1 D3:1'),
        B('C4:2 C4:2', 'C . Dm7 C/E', 'C3:2 D3:1 E3:1'),
        b1, b2,
        B('Bb4:1 A4:.5 F4:.5 G4:1 G4:1', 'Gm F/A:.5 Dm:.5 C7sus4 C7', 'G2:1 A2:.5 D3:.5 C3:1 C3:1'),
        B('F4:3', 'F . .', 'F2:3'),
    ]
    return dict(
        name='bethlehem', title='O LITTLE TOWN OF BETHLEHEM', q=60, transpose=0, pickup=p,
        passes=[bars, bars],
        lead=['VOICE_OOHS', 'CLARINET'], lead2=[None, 'CELESTA'],
        alto='STRING_ENSEMBLE_2', tenor='STRING_ENSEMBLE_2', bass='CELLO', bass_down=False,
        extra='harp',
    )


def coventry():
    refrain = [
        B('G4:1 G4:1 F#4:1', 'Gm . D7/A', 'G3:1 G3:1 A3:1'),  # Lul- ly, lul-
        B('G4:2 Bb4:1', 'Gm . Bb/D', 'G3:2 D3:1'),  # la, thou
        B('A4:1.5 A4:.5 G4:.5 G4:.5', 'F . Gm', 'F3:2 G3:1'),  # lit- tle ti- ny
        B('F#4:3', 'D . .', 'D3:3'),  # child,
        B('G4:1 A4:1 Bb4:1', 'Gm F Bb/D', 'G3:1 F3:1 D3:1'),  # By, by, lul-
        B('C5:1 A4:2', 'Cm F .', 'C3:1 F3:2'),  # ly, lul-
        B('G4:3', 'Gm . .', 'G3:3'),  # lay.
    ]
    verse = [
        B('G4:1 G4:1 F#4:1', 'Gm . D7/A', 'G3:1 G3:1 A3:1'),  # O sis- ters
        B('G4:2 Bb4:1', 'Gm . Bb/D', 'G3:2 D3:1'),  # too, how
        B('A4:2 G4:1', 'F . Gm', 'F3:2 G3:1'),  # may we
        B('F#4:3', 'D . .', 'D3:3'),  # do
        B('G4:1 A4:1 Bb4:1', 'Gm F Bb/D', 'G3:1 F3:1 D3:1'),  # For to pre-
        B('C5:1 A4:2', 'Cm F .', 'C3:1 F3:2'),  # serve this
        B('G4:3', 'Gm . .', 'G3:3'),  # day
        B('G4:2 D5:1', 'Gm . Bb/D', 'G3:2 D3:1'),  # This
        B('C5:2 Bb4:1', 'F . Bb', 'F3:2 Bb2:1'),  # poor young-
        B('A4:2 Bb4:1', 'Dm . Gm', 'D3:2 G2:1'),  # ling for
        B('A4:2 G4:1', 'F7/C Dm7 Eb', 'C3:1 D3:1 Eb3:1'),  # whom we
        B('F#4:3', 'D . .', 'D3:3'),  # sing,
        B('G4:1 F#4:1 G4:1', 'Gm/Bb D7/A Gm', 'Bb2:1 A2:1 G2:1'),  # By, by, lul-
        B('C5:1 A4:2', 'F7/C Dsus4 D', 'C3:1 D3:2'),  # ly, lul-
        B('B4:3', 'G . .', 'G2:3'),  # lay.
    ]
    return dict(
        name='coventry', title='COVENTRY CAROL', q=84, transpose=0,
        passes=[refrain + verse, verse + refrain],
        lead=['RECORDER', 'OBOE'], lead2=[None, 'VOICE_OOHS'],
        alto='STRING_ENSEMBLE_2', tenor='STRING_ENSEMBLE_2', bass='CELLO', bass_down=False,
        extra='harp',
    )


def bells():
    # Leontovych's Shchedryk, the tune of the Carol of the Bells
    o = 'Bb4:1 A4:.5 Bb4:.5 G4:1'
    p = 'D5:1 C5:.5 D5:.5 Bb4:1'

    def rep(n):
        return '%s:1 %s:.5 %s:.5 %s:1' % (n, n, n, n)
    b = [B(o, 'Gm . .', 'G2:3')] * 4
    b += [B(o, c + ' . .', n + ':3') for c, n in [('Gm', 'G2'), ('Gm/F', 'F2'), ('Eb', 'Eb2'), ('Gm/D', 'D2')]]
    b += [B(o, c + ' . .', n + ':3') for c, n in [('Eb', 'Eb3'), ('Bb', 'Bb2'), ('Cm', 'C3'), ('Gm', 'G2')]]
    b += [B(o, c + ' . .', rep(n)) for c, n in [('Cm7/Eb', 'Eb3'), ('Gm', 'G3'), ('Cm', 'C3'), ('Gm', 'G3')]]
    b += [B(p, c, rep('G3')) for c in ['Gm . .', 'C7/G . .', 'Gm7 Cm/G Gm', 'Gm Cm/G Gm']]
    lo = 'Bb2:1 A2:.5 Bb2:.5 G2:1'
    b += [
        B('G5:1 G5:.5 G5:.5 F5:.5 Eb5:.5', 'Gm/Bb Eb/Bb Cm/G', lo),
        B('D5:1 D5:.5 D5:.5 C5:.5 Bb4:.5', 'Gm/Bb . Gm', lo),
        B('C5:1 C5:.5 C5:.5 D5:.5 C5:.5', 'Cm/Bb . Cm/G', lo),
        B('G4:1 G4:.5 G4:.5 G4:1', 'Gm/Bb . Gm', lo),
    ]
    up = 'D4:.5 E4:.5 F#4:.5 G4:.5 A4:.5 Bb4:.5'
    top = 'C5:.5 D5:.5 C5:1 Bb4:1'
    b += [
        B(up, 'D . .', 'D3:3'),
        B(top, 'C7/D D7 Gm/D', 'D3:3'),
        B(up, 'D . .', 'D3:3'),
        B(top, 'C7/D D7 Eb', 'D3:2 Eb3:1'),
    ]
    b += [B(o, c + ' . .', n + ':3') for c, n in [('Gm/F', 'F3'), ('Cm7/Eb', 'Eb3'), ('Gm/D', 'D3'), ('Cm7', 'C3')]]
    first = B(o, 'Gm . .', 'G2:2 R:1')
    end = [
        B('G4:3', 'Gm . .', 'G2:3'),
        B('G4:3', 'Gm . .', 'G2:3'),
        B('G4:3', 'Gm . .', 'G2:3'),
        B('D5:1 C5:.5 D5:.5 G4:1', 'Gm . .', 'G2:3'),
    ]
    # Round once, from the second bar, then the ending
    return dict(
        name='bells', title='CAROL OF THE BELLS', q=50, transpose=0,
        passes=[b + [first], b[1:] + end],
        lead=['PIZZICATO_STRINGS', 'CHOIR_AAHS'], lead2=[None, 'GLOCKENSPIEL'],
        alto='STRING_ENSEMBLE_1', tenor='STRING_ENSEMBLE_1', bass='CELLO', bass_down=False,
        extra='bells',
    )


def midnight():
    p = B('F4:.5 G4:.5', 'F', 'F3:1')  # It
    bars = [
        B('A4:1 G4:1 F4:1 G4:.5 A4:.5', 'F C F Gm/Bb', 'F3:1 C3:1 F3:1 Bb2:.5 A2:.5'),  # came up- on the
        B('Bb4:1 A4:1 G4:1 C5:1', 'C7/G F C C7/Bb', 'G2:1 F2:1 C3:1 Bb2:1'),  # mid- night clear, That
        B('C5:1 A4:1 Bb4:.5 C5:.5 D5:1', 'F/A F Bb/D Bb', 'A2:1 F2:1 D3:1 Bb2:1'),  # glo- rious song of
        B('C5:3 A4:.5 Bb4:.5', 'F . . F', 'F2:3 F3:1'),  # old, From
        B('C5:1 C5:1 A4:1 F4:1', 'C . Dm .', 'C3:1 C3:1 D3:1 D3:1'),  # an- gels bend- ing
        B('Bb4:1 A4:1 G4:1 F4:.5 G4:.5', 'Bb F C F', 'Bb2:1 F3:1 C3:1 F3:1'),  # near the earth, To
        B('A4:.5 Bb4:.5 C5:1 A4:1 G4:1', 'Dm F/A F/C C7', 'D3:1 A2:.5 Bb2:.5 C3:1 C3:1'),  # touch their harps of
        B('F4:3 F4:1', 'F . . Dm', 'F2:3 D3:1'),  # gold; "Peace
        B('E4:1 D4:1 E4:1 G4:1', 'A7/E Dm/F Gm Am7', 'E3:1 F3:1 G3:1 A3:1'),  # on the earth, good
        B('F4:1.5 E4:.5 D4:1 A4:1', 'Dm:1.5 A7/D:.5 Dm G7/D', 'D3:1.5 D3:.5 D3:1 D3:1'),  # will to men, From
        B('G4:1 F4:1 E4:1 D4:1', 'C/E Dm/F C/G G7', 'E3:1 F3:1 G3:1 G2:1'),  # heav'n's all- gra- cious
        B('C4:3 C4:1', 'C . . C', 'C3:3 C3:1'),  # King." The
        B('C5:1 Bb4:1 A4:1 G4:.5 A4:.5', 'F/A C7/Bb D7 Gm/D', 'A2:1 Bb2:.5 C3:.5 D3:1 D3:1'),  # world in sol- emn
        B('Bb4:1 A4:1 G4:1 F4:.5 G4:.5', 'Gm F/A C Dm', 'G2:1 A2:.5 Bb2:.5 C3:1 D3:1'),  # still- ness lay, To
        B('A4:.5 Bb4:.5 C5:1 A4:1 G4:1', 'F/A F F/C C7', 'A2:1 G2:.5 F2:.5 C3:1 C3:1'),  # hear the an- gels
        B('F4:3', 'F . .', 'F2:3'),  # sing.
    ]
    return dict(
        name='midnight', title='IT CAME UPON THE MIDNIGHT CLEAR', q=82, transpose=0, pickup=p,
        passes=[bars, bars],
        lead=['CLARINET', 'FRENCH_HORN'], lead2=[None, 'CHOIR_AAHS'],
        alto='STRING_ENSEMBLE_1', tenor='STRING_ENSEMBLE_1', bass='CELLO', bass_down=False,
        extra='harp',
    )


def shepherds():
    p = B('G4:1', 'G', 'G3:1')  # While
    bars = [
        B('B4:1.5 B4:.5 A4:1 G4:1', 'G . D Em', 'G3:1.5 G3:.5 D3:1 E3:1'),  # shep- herds watched their
        B('C5:1 C5:1 B4:1 A4:1', 'C . G D', 'C3:1 C3:1 G3:1 D3:1'),  # flocks by night, All
        B('B4:1 D5:1 D5:1 C#5:1', 'G D/F# A .', 'G3:1 F#3:1 A3:1 A3:1'),  # seat- ed on the
        B('D5:3 B4:1', 'D . . G', 'D3:3 G3:1'),  # ground, The
        B('E5:1.5 D5:.5 C5:1 B4:1', 'C G C/E G', 'C3:1.5 G2:.5 E3:1 G3:1'),  # an- gel of the
        B('A4:1 G4:1 F#4:1 B4:1', 'D Em B G', 'D3:1 E3:1 B2:1 G3:1'),  # Lord came down, And
        B('A4:1 G4:1 G4:1 F#4:1', 'D Em C D', 'D3:1 E3:1 C3:1 D3:1'),  # glo- ry shone a-
        B('G4:3', 'G . .', 'G2:3'),  # round.
    ]
    return dict(
        name='shepherds', title='WHILE SHEPHERDS WATCHED', q=72, transpose=0, pickup=p,
        passes=[bars, bars, bars],
        lead=['CHURCH_ORGAN', 'TRUMPET', 'TRUMPET'], lead2=[None, None, 'CHOIR_AAHS'],
        alto='CHURCH_ORGAN', tenor='CHURCH_ORGAN', bass='CHURCH_ORGAN', bass_down=False,
        extra='timpani',
    )


def manger():
    p = B('C4:1', 'C', 'C3:1')  # A-
    a1 = B('F4:1 F4:1 G4:.5 A4:.5', 'F . C7', 'F2:1 A2:1 C3:1')
    a2 = B('F4:1 F4:1 A4:.5 Bb4:.5', 'F . .', 'F3:1 C3:1 F2:1')
    a3 = B('C5:1 C5:1 D5:1', 'F/A . Dm', 'A2:2 D3:1')
    a4 = B('Bb4:2 G4:.5 A4:.5', 'Gm . C7', 'G2:2 C3:1')
    a5 = B('Bb4:1 Bb4:1 C5:1', 'C7 . C7/Bb', 'C3:2 Bb2:1')
    a6 = B('A4:1 A4:1 F4:.5 A4:.5', 'F/A . F', 'A2:2 F2:1')
    bars = [
        a1, a2, a3, a4, a5, a6,  # Away in a manger ... laid down
        B('G4:1 D4:1 F4:1', 'G7 . G7/B', 'G2:2 B2:1'),  # down his sweet
        B('E4:2 C4:1', 'C . C7/Bb', 'C3:2 Bb2:1'),  # head. The
        a1, a2, a3, a4, a5, a6,  # stars in the bright sky ... Jesus a-
        B('G4:1 D4:1 E4:1', 'Gm/Bb . C7', 'Bb2:2 C3:1'),  # sleep on the
        B('F4:2', 'F .', 'F2:2'),  # hay.
    ]
    return dict(
        name='manger', title='AWAY IN A MANGER', q=70, transpose=0, pickup=p,
        passes=[bars, bars],
        lead=['MUSIC_BOX', 'VOICE_OOHS'], lead2=[None, 'CELESTA'],
        alto='STRING_ENSEMBLE_2', tenor='STRING_ENSEMBLE_2', bass='CELLO', bass_down=False,
        extra='harp',
    )


def winter_snow():
    bars = [
        B('G4:1.5 A4:.5 G4:1 F#4:1', 'G . Am7 Bm', 'G2:2 A2:1 B2:1'),  # See a- mid the
        B('E4:1.5 D4:.5 D4:2', 'C D7/C G .', 'C3:2 G2:2'),  # win- ter's snow,
        B('G4:1 A4:1 C5:1 B4:1', 'G Bm7/F# C/E G', 'G3:1 F#3:1 E3:1 G3:1'),  # Born for us on
        B('B4:1.5 A4:.5 A4:2', 'G/D A7/D D D7/C', 'D3:2 D3:1 C3:1'),  # earth be- low;
        B('G4:1.5 A4:.5 G4:1 F#4:1', 'G/B G Am7 Bm', 'B2:1 G2:1 A2:1 B2:1'),  # See the ten- der
        B('E4:1.5 D4:.5 D4:2', 'C D7/C G D/F#', 'C3:2 G3:1 F#3:1'),  # Lamb ap- pears,
        B('G4:1 A4:1 B4:1 C5:1', 'Em Am7/E G/D C', 'E3:2 D3:1 C3:1'),  # Pro- mised from e-
        B('A4:1.5 G4:.5 G4:2', 'D7sus4 D7 G .', 'D3:2 G2:2'),  # ter- nal years.
        B('D5:1.5 D5:.5 C5:1 B4:1', 'G . C/G G', 'G3:1.5 G3:.5 G3:1 G3:1'),  # Hail, thou ev- er
        B('A4:1 G4:1 F#4:2', 'D7/F# G D .', 'F#3:1 G3:1 D3:2'),  # bless- ed morn;
        B('D5:1.5 D5:.5 C5:1 B4:1', 'G/B . C G', 'B2:1.5 B2:.5 C3:1 G2:1'),  # Hail, re- demp- tion's
        B('A4:1 G4:1 F#4:2', 'Am G/B D .', 'A2:1 B2:.5 C3:.5 D3:2'),  # hap- py dawn;
        B('G4:1.5 A4:.5 G4:1 F#4:1', 'Em . A7 Bm', 'E3:1.5 E3:.5 A2:1 B2:1'),  # Sing through all Je-
        B('E4:1.5 D4:.5 D4:2', 'Em7/G A7 D D7/C', 'G2:1 A2:1 D3:1 C3:1'),  # ru- sa- lem:
        B('D5:1.5 B4:.5 G4:1 C5:1', 'G/B . C Am7', 'B2:1.5 B2:.5 C3:1 A2:1'),  # Christ is born in
        B('B4:1 A4:1 G4:2', 'Bm/D D7 G .', 'D3:1 D3:1 G2:2'),  # Beth- le- hem.
    ]
    return dict(
        name='winter_snow', title="SEE AMID THE WINTER'S SNOW", q=76, transpose=0,
        passes=[bars, bars],
        lead=['FLUTE', 'FRENCH_HORN'], lead2=[None, 'CHOIR_AAHS'],
        alto='STRING_ENSEMBLE_1', tenor='STRING_ENSEMBLE_1', bass='CELLO', bass_down=False,
        extra='harp',
    )


def three_kings():
    k1 = B('B4:1 A4:.5 G4:1 E4:.5', 'Em:1.5 Em:1.5', 'E3:1 E3:.5 E3:1 E3:.5')  # We three kings of
    k2 = B('F#4:.5 G4:.5 F#4:.5 E4:1 R:.5', 'B7:1.5 Em:1.5', 'B2:.5 B2:.5 B2:.5 E3:1 R:.5')  # O- ri- ent are,
    r1 = B('G4:1 G4:.5 G4:1 D4:.5', 'G:3', 'G3:1 G3:.5 G3:1 G3:.5')  # O star of won- der,
    r2 = B('G4:1 E4:.5 G4:1 R:.5', 'C:1.5 G:1.5', 'C3:1 C3:.5 G2:1 R:.5')  # star of night,
    bars = [
        k1, k2, k1, k2,
        B('G4:1 G4:.5 A4:1 A4:.5', 'Em:1.5 D:1.5', 'E3:1 E3:.5 D3:1 D3:.5'),  # Field and foun- tain,
        B('B4:1 B4:.5 D5:.5 C5:.5 B4:.5', 'G:3', 'G3:1 G3:.5 B2:.5 F#2:.5 G2:.5'),  # moor and moun- tain,
        B('A4:.5 B4:.5 A4:.5 G4:1 F#4:.5', 'Am:1.5 Em:1 B7:.5', 'A2:.5 A2:.5 A2:.5 B2:1 B2:.5'),  # Fol- low- ing yon- der
        B('E4:1 R:.5 F#4:1 A4:.5', 'Em:1.5 D7:1.5', 'E3:1 R:.5 D3:1.5'),  # star. O
        r1, r2, r1, r2,
        B('G4:1 G4:.5 A4:1 B4:.5', 'Em:1.5 D:1 G:.5', 'E3:1 E3:.5 D3:1 G2:.5'),  # West- ward lead- ing,
        B('C5:1 B4:.5 A4:1 B4:.5', 'C:1 G:.5 D:1 G:.5', 'C3:1 G2:.5 D3:1 G2:.5'),  # still pro- ceed- ing,
        B('G4:1 G4:.5 G4:1 D4:.5', 'G:1 C:.5 G:1.5', 'G3:1 G3:.5 G3:1 B2:.5'),  # Guide us to thy
        B('G4:1 E4:.5 G4:1.5', 'C:1.5 G:1.5', 'C3:1 C3:.5 G2:1.5'),  # per- fect light.
    ]
    return dict(
        name='three_kings', title='WE THREE KINGS', q=58, transpose=0,
        passes=[bars, bars],
        lead=['OBOE', 'TRUMPET'], lead2=[None, 'BRASS_SECTION'],
        alto='STRING_ENSEMBLE_1', tenor='STRING_ENSEMBLE_1', bass='CELLO', bass_down=False,
        extra='timpani',
    )


def jingle():
    d1 = B('D4:1 B4:1 A4:1 G4:1', 'G . . .', 'G2:2 D3:2')
    c1 = B('B4:1 B4:1 B4:2', 'G . . .', 'G2:2 D3:2')  # Jin- gle bells,
    c3 = B('B4:1 D5:1 G4:1.5 A4:.5', 'G . . .', 'G2:2 B2:2')  # jin- gle all the
    c4 = B('B4:4', 'G . . .', 'G2:2 D3:2')  # way!
    c5 = B('C5:1 C5:1 C5:1.5 C5:.5', 'C . . .', 'C3:2 G2:2')  # Oh, what fun it
    c6 = B('C5:1 B4:1 B4:1 B4:.5 B4:.5', 'G . . .', 'G2:2 D3:2')  # is to ride in a
    verse = [
        d1,  # Dash- ing through the
        B('D4:3 D4:.5 D4:.5', 'G . . .', 'G2:2 D3:2'),  # snow, in a
        d1,  # one- horse o- pen
        B('E4:4', 'C . . .', 'C3:2 G2:2'),  # sleigh,
        B('E4:1 C5:1 B4:1 A4:1', 'Am . . .', 'A2:2 E3:2'),  # O'er the fields we
        B('F#4:4', 'D7 . . .', 'D3:2 A2:2'),  # go,
        B('D5:1 D5:1 C5:1 A4:1', 'D7 . . .', 'D3:2 F#3:2'),  # laugh- ing all the
        B('B4:4', 'G . . .', 'G2:2 D3:2'),  # way;
        d1,  # Bells on bob- tail
        B('D4:4', 'G . . .', 'G2:2 D3:2'),  # ring,
        B('D4:1 B4:1 A4:1 G4:1', 'G . . .', 'G2:2 B2:2'),  # mak- ing spir- its
        B('E4:3 E4:1', 'C . . .', 'C3:2 G2:2'),  # bright; what
        B('E4:1 C5:1 B4:1 A4:1', 'Am . . .', 'A2:2 E3:2'),  # fun it is to
        B('D5:1 D5:1 D5:1 D5:1', 'G . . .', 'G2:2 B2:2'),  # ride and sing a
        B('E5:1 D5:1 C5:1 A4:1', 'D7 . . .', 'D3:2 F#3:2'),  # sleigh- ing song to-
        B('G4:2 D5:2', 'G . D7 .', 'G2:2 D3:2'),  # night! Oh!
    ]
    chorus = [
        c1, c1, c3, c4, c5, c6,
        B('B4:1 A4:1 A4:1 B4:1', 'A7 . . .', 'A2:2 E3:2'),  # one- horse o- pen
        B('A4:2 D5:2', 'D7 . . .', 'D3:2 A2:2'),  # sleigh, hey!
        c1, c1, c3, c4, c5, c6,
        B('D5:1 D5:1 C5:1 A4:1', 'D7 . . .', 'D3:2 F#3:2'),  # one- horse o- pen
        B('G4:4', 'G . . .', 'G2:4'),  # sleigh!
    ]
    return dict(
        name='jingle', title='JINGLE BELLS', q=46, transpose=0,
        passes=[verse + chorus, chorus],
        lead=['CLARINET', 'TRUMPET'], lead2=[None, 'GLOCKENSPIEL'],
        alto='ACOUSTIC_GRAND_PIANO', tenor='ACOUSTIC_GRAND_PIANO', bass='ACOUSTIC_BASS', bass_down=False,
        extra='jingle',
    )


CAROLS = [ding_dong, god_rest, holly, hark, bethlehem,
          coventry, bells, midnight, shepherds, manger, winter_snow, three_kings, jingle]

# ----------------------------------------------------------------------------
# Arranging


class Track:
    def __init__(self, channel, program, expression, reverb, pan):
        self.channel = channel
        self.ev = []  # (tick, order, op, a, b)
        self.cc(0, CC_EXPRESSION, expression)
        self.cc(0, CC_REVERB, reverb)
        self.cc(0, CC_PAN, pan)
        # The drums have no instrument to choose
        if program:
            self.program(0, program)

    def program(self, t, p):
        self.ev.append((t, 0, 'SEQ_PROGRAM', GM[p], 0))

    def cc(self, t, c, v):
        self.ev.append((t, 0, 'SEQ_CC', c, v))

    def play(self, t, n, length, v):
        # Let go a little early, so the same note again is heard
        gap = 3 if length > 12 else 1
        self.ev.append((t, 2, 'SEQ_ON', n, v))
        self.ev.append((t + length - gap, 1, 'SEQ_OFF', n, 0))

    def steps(self, end):
        out = []
        now = 0
        for t, _, op, a, b in sorted(self.ev):
            wait = t - now
            while wait > 255:
                out.append((255, 'SEQ_REST', 0, 0))
                wait -= 255
            out.append((wait, op, a, b))
            now = t
        wait = end - now
        while wait > 255:
            out.append((255, 'SEQ_REST', 0, 0))
            wait -= 255
        out.append((wait, 'SEQ_END', 0, 0))
        return out


def voice(pcs, lo, hi, near):
    """The note of the chord between lo and hi nearest near"""
    best = None
    for n in range(lo, hi + 1):
        if n % 12 in pcs and (best is None or abs(n - near) < abs(best - near)):
            best = n
    return best


def arrange(c):
    q = c['q']
    tr = c['transpose']
    # The whole carol as a list of bars, with the pass each is in
    seq = []
    for i, bars in enumerate(c['passes']):
        if c.get('pickup'):
            seq.append((i, c['pickup']))
        seq.extend((i, b) for b in bars)

    lead = Track(0, c['lead'][0], 110, 60, 64)
    lead2 = Track(1, c['lead2'][1] or c['lead'][0], 70, 70, 80)
    alto = Track(2, c['alto'], 72, 70, 48)
    tenor = Track(3, c['tenor'], 68, 70, 80)
    bass = Track(4, c['bass'], 100, 55, 64)
    extra_prog = {'bells': 'TUBULAR_BELLS', 'timpani': 'TIMPANI', 'harp': 'ORCHESTRAL_HARP',
                  'jingle': None, 'none': None}[c['extra']]
    extra = Track(GM_DRUM_CHANNEL if c['extra'] == 'jingle' else 5, extra_prog,
                  70 if c['extra'] in ('bells', 'jingle') else 80, 60 if c['extra'] == 'jingle' else 80, 40)

    t = 0
    a_last, t_last = None, None
    last_pass = len(c['passes']) - 1
    prev_pass = 0
    n_bars = len(seq)
    for k, (pi, bar) in enumerate(seq):
        final = k == n_bars - 1
        # Slowing to the end: the last bar's last notes held on
        hold = 2 * q if final else 0
        if pi != prev_pass:
            # The second time through, other instruments
            lead.program(t, c['lead'][pi])
            prev_pass = pi
        # Melody, accented on the beat
        bt = 0.0
        for idx, (n, d) in enumerate(bar.mel):
            ln = int(round(d * q)) + (hold if idx == len(bar.mel) - 1 else 0)
            if n is not None:
                on_beat = abs(bt - round(bt)) < 1e-6
                v = 104 if bt == 0 else 94 if on_beat else 86
                st = t + int(round(bt * q))
                lead.play(st, n + tr, ln, v)
                if pi == last_pass and c['lead2'][pi]:
                    up = 12 if c['lead2'][pi] in ('CELESTA', 'GLOCKENSPIEL') else 0
                    lead2.play(st, n + tr + up, ln, v - 10)
            bt += d
        # The melody's note at a time in the bar
        def mel_at(b):
            x = 0.0
            for n, d in bar.mel:
                if x - 1e-6 <= b < x + d - 1e-6:
                    return n
                x += d
            return None
        # Alto and tenor from the chords, below the tune
        bt = 0.0
        for idx, ((root, pcs, _), d) in enumerate(bar.ch):
            ln = int(round(d * q)) + (hold if idx == len(bar.ch) - 1 else 0)
            m = mel_at(bt) or (a_last or 64) + 4
            # The highest the voices go, under the tune
            hi = m - 3
            a = voice(pcs, max(hi - 10, 52), hi, a_last if a_last else hi - 3)
            if a is None:
                a = voice(pcs, 50, 70, 60)
            tn = voice([p for p in pcs if p != a % 12] or pcs, max(a - 9, 45), a - 3, t_last if t_last else a - 5)
            if tn is None:
                tn = voice(pcs, 43, a - 1, a - 5)
            st = t + int(round(bt * q))
            alto.play(st, a + tr, ln, 70)
            if tn is not None:
                tenor.play(st, tn + tr, ln, 66)
            a_last, t_last = a, tn
            # The extra part
            if c['extra'] == 'harp':
                # Broken chords in quavers, up from the bass
                bass_n = voice([root], 43, 54, 48)
                arp = [bass_n, voice(pcs, bass_n + 5, bass_n + 9, bass_n + 7),
                       bass_n + 12, voice(pcs, bass_n + 14, bass_n + 18, bass_n + 16)]
                steps = int(round(d * 2))
                for e in range(steps):
                    n = arp[(int(round(bt * 2)) + e) % 4]
                    extra.play(st + e * q // 2, n + tr, q, 58 if e % 2 else 66)
            bt += d
        if c['extra'] == 'bells':
            # Ringing out on the first and third beats: the root, then the fifth
            for beat in (0, 2):
                if beat >= bar.beats:
                    continue
                x, ch = 0.0, bar.ch[0][0]
                for cc, d in bar.ch:
                    if x <= beat + 1e-6:
                        ch = cc
                    x += d
                pc = ch[0] if beat == 0 else (ch[0] + 7) % 12
                n = voice([pc], 67, 78, 72)
                extra.play(t + beat * q, n + tr, 2 * q, 72 if beat == 0 else 60)
        if c['extra'] == 'jingle':
            # Sleigh bells: a tambourine shaken in quavers, harder on the
            # beat, and a soft bass drum on the first and third
            for e in range(int(round(bar.beats * 2))):
                extra.play(t + e * q // 2, GM_DRUM_TAMBOURINE, q // 2, 70 if e % 2 else 92)
                if e % 4 == 0:
                    extra.play(t + e * q // 2, GM_DRUM_BASS, q // 2, 70)
        if c['extra'] == 'timpani' and bar.beats >= 3:
            root = bar.ch[0][0][0]
            n = voice([root], 41, 52, 46)
            if root in ((c['passes'][0][0].ch[0][0][0]), (c['passes'][0][0].ch[0][0][0] + 7) % 12) or final:
                extra.play(t, n + tr, q, 90 if final else 70)
        # Bass
        bt = 0.0
        for idx, (n, d) in enumerate(bar.bass):
            ln = int(round(d * q)) + (hold if idx == len(bar.bass) - 1 else 0)
            if n is not None:
                bass.play(t + int(round(bt * q)), n + tr - (12 if c['bass_down'] else 0), ln, 96 if bt == 0 else 86)
            bt += d
        t += int(round(bar.beats * q))
    # Room for the last chord to ring
    end = t + 2 * q + q
    tracks = [lead, alto, tenor, bass] + ([extra] if c['extra'] != 'none' else [])
    if any(c['lead2']):
        tracks.insert(1, lead2)
    return tracks, end


def emit(out, c, tracks, end):
    name = c['name']
    for tk in tracks:
        steps = tk.steps(end)
        out.append('static const SeqStep_t _%s_%u[] = {' % (name, tk.channel))
        line = '\t'
        for w, op, a, b in steps:
            s = '{ %u, %s, %u, %u }, ' % (w, op, a, b)
            if len(line) + len(s) > 100:
                out.append(line.rstrip())
                line = '\t'
            line += s
        out.append(line.rstrip())
        out.append('};')
    out.append('static const SeqTrack_t _%s[] = {' % name)
    for tk in tracks:
        out.append('\t{ %u, _%s_%u },' % (tk.channel, name, tk.channel))
    out.append('};')
    out.append('')
    return '%.0f seconds, %u steps' % (end / SEQ_HZ, sum(len(tk.steps(end)) for tk in tracks))


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    path = os.path.join(here, '..', 'src', 'xm_sound_data.c')
    header = os.path.join(here, '..', 'src', 'xm_carols.h')
    out = [
        '// Copyright (c) 2024 fruit-bat.',
        '',
        '// The carols, written by tools/make_carols.py: change that, not this.',
        '',
        '#include "xm_sound.h"',
        '',
    ]
    done = []
    for f in CAROLS:
        c = f()
        tracks, end = arrange(c)
        info = emit(out, c, tracks, end)
        done.append((c, len(tracks)))
        print('%-12s %s' % (c['name'], info))
    out.append('const SeqTune_t xm_carol_data[XM_CAROLS] = {')
    for c, n in done:
        out.append('\t{ _%s, %u, false },' % (c['name'], n))
    out.append('};')
    out.append('')
    out.append('const char* const xm_carol_names[XM_CAROLS] = {')
    for c, n in done:
        out.append('\t"%s",' % c['title'])
    out.append('};')
    with open(path, 'w') as fh:
        fh.write('\n'.join(out) + '\n')
    with open(header, 'w') as fh:
        fh.write('\n'.join([
            '// Copyright (c) 2024 fruit-bat.',
            '',
            '// Written by tools/make_carols.py: change that, not this.',
            '#pragma once',
            '',
            '// How many carols there are, played in this order',
            '#define XM_CAROLS %u' % len(done),
            '',
        ]))
    print('wrote', os.path.relpath(path), 'and', os.path.relpath(header))


if __name__ == '__main__':
    sys.exit(main())

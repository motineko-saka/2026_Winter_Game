# -*- coding: utf-8 -*-
"""BGM を 作る（メロディと コードを 下に かいて、プログラムで 演奏した 音）

  python Tools/make_bgm.py            … まだ ない 曲だけ 作る（さしかえた 曲は 上書きしない）
  python Tools/make_bgm.py cave       … その 曲だけ 作りなおす
  python Tools/make_bgm.py all        … ぜんぶ 作りなおす

  Data/Sound/BGM/<名前>.ogg（32000Hz・ステレオ）。ffmpeg が いる
  どの 場所で どの 曲が 鳴るかは Scr/AppSystem/Audio/SoundTable.cpp の GetFieldBgm

  かきかた：1小節ずつ。メロディは「音名オクターブ:長さ」（長さは 8ぶ音符が 1。- は 休み）。コードは 1小節に 1つか「Am|E」で 半分ずつ
"""
import os
import subprocess
import sys
import zlib

import numpy as np

SR = 32000
OUT = 'Data/Sound/BGM/'
NOTE = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
QUAL = {'': (0, 4, 7), 'm': (0, 3, 7), '7': (0, 4, 7, 10), 'm7': (0, 3, 7, 10), 'M7': (0, 4, 7, 11), 'dim': (0, 3, 6), 'sus4': (0, 5, 7), 'add9': (0, 4, 7, 14)}

SONGS = {
    # 大きな 街：チェンバロと フルートの 上品な 曲
    'city': dict(bpm=116, beat=8, lead='flute', lead2='harpsi', comp='alberti', comp_voice='harpsi', pad=0.32, drums='light', gain=1.0, song=[
        ('C', 'E5:1 G5:1 C6:2 B5:1 G5:1 E5:2'), ('Am', 'A5:2 C6:1 B5:1 A5:2 E5:2'), ('F', 'F5:1 A5:1 C6:2 A5:1 F5:1 A5:2'), ('G', 'G5:3 A5:1 G5:2 D5:2'),
        ('C', 'E5:1 G5:1 C6:2 D6:1 C6:1 G5:2'), ('Em', 'B5:2 G5:1 E5:1 B5:3 G5:1'), ('F', 'A5:1 G5:1 F5:2 A5:2 C6:2'), ('G', 'B5:4 G5:2 -:2'),
        ('Am', 'C6:2 B5:1 A5:1 E5:2 A5:2'), ('Em', 'B5:2 A5:1 G5:1 E5:4'), ('F', 'A5:2 G5:1 F5:1 C5:2 F5:2'), ('C', 'E5:2 G5:2 C6:4'),
        ('Dm', 'D6:2 C6:1 A5:1 F5:2 A5:2'), ('G', 'B5:2 A5:1 G5:1 D5:2 G5:2'), ('Am', 'C6:2 A5:1 E5:1 A5:4'), ('G', 'B5:2 D6:2 G5:2 -:2'),
        ('F', 'A5:3 C6:1 A5:2 F5:2'), ('G', 'B5:3 D6:1 B5:2 G5:2'), ('Em', 'G5:2 B5:2 E6:3 D6:1'), ('Am', 'C6:2 B5:2 A5:4'),
        ('Dm', 'F5:1 A5:1 D6:2 C6:1 A5:1 F5:2'), ('G7', 'F5:2 D5:2 G5:2 B5:2'), ('C', 'C6:3 G5:1 E5:2 G5:2'), ('C|G', 'C6:4 -:1 G5:1 A5:1 B5:1')]),
    # 洞窟：しずくの ような ベルと ひくい 音
    'cave': dict(bpm=76, beat=8, lead='bell', lead2='flute', comp='drip', comp_voice='bell', pad=0.75, drums='', gain=0.9, echo=0.42, song=[
        ('Dm', 'A5:3 -:3 F5:2'), ('Dm', 'D5:4 -:4'), ('Bb', 'D6:3 C6:1 Bb5:4'), ('A', 'A5:6 -:2'),
        ('Dm', 'F5:3 -:1 A5:2 D6:2'), ('C', 'C6:4 G5:4'), ('Bb', 'Bb5:3 A5:1 F5:4'), ('A', 'E5:6 -:2'),
        ('Gm', 'G5:3 Bb5:1 D6:4'), ('Dm', 'A5:4 F5:4'), ('Bb', 'F5:2 G5:2 Bb5:4'), ('A', 'C#6:4 A5:4'),
        ('Gm', 'D6:3 C6:1 Bb5:2 G5:2'), ('Dm', 'A5:4 D5:4'), ('Em7', 'G5:4 E5:4'), ('A', 'A5:6 -:2')]),
    # ピラミッド・遺跡：すなの 国の 音階と たいこ
    'ruins': dict(bpm=104, beat=8, lead='reed', lead2='pluck', comp='ostinato', comp_voice='pluck', pad=0.40, drums='desert', gain=0.95, song=[
        ('E', 'E5:2 F5:1 G#5:1 A5:2 G#5:1 F5:1'), ('E', 'E5:3 F5:1 E5:4'), ('F', 'A5:2 C6:2 B5:1 A5:1 F5:2'), ('E', 'G#5:2 F5:1 E5:1 E5:4'),
        ('E', 'B5:2 A5:1 G#5:1 A5:1 B5:1 C6:2'), ('F', 'C6:3 B5:1 A5:2 F5:2'), ('Dm', 'A5:1 G5:1 F5:2 D5:2 F5:2'), ('E', 'E5:6 -:2'),
        ('Am', 'E6:3 D6:1 C6:2 A5:2'), ('F', 'C6:2 B5:1 A5:1 F5:4'), ('Dm', 'D6:2 C6:1 B5:1 A5:2 F5:2'), ('E', 'G#5:3 A5:1 B5:4'),
        ('Am', 'C6:1 B5:1 A5:2 E5:2 A5:2'), ('F', 'A5:2 G5:1 F5:1 C5:4'), ('F', 'F5:1 G5:1 A5:2 C6:2 A5:2'), ('E', 'B5:2 G#5:2 E5:3 -:1')]),
    # まよいやしき：すこし こわい オルゴールの ワルツ（3びょうし）
    'mansion': dict(bpm=126, beat=6, lead='music_box', lead2='reed', comp='waltz', comp_voice='pizz', pad=0.40, drums='', gain=0.95, echo=0.3, song=[
        ('Cm', 'G5:2 Eb5:2 C5:2'), ('Cm', 'D5:1 Eb5:1 G5:4'), ('Fm', 'Ab5:2 F5:2 C5:2'), ('G', 'B4:2 D5:2 G5:2'),
        ('Cm', 'C6:2 G5:2 Eb5:2'), ('Ab', 'C6:1 Bb5:1 Ab5:4'), ('Fm|G', 'Ab5:2 F5:1 G5:2 D5:1'), ('Cm', 'C5:4 -:2'),
        ('Ab', 'Eb6:2 C6:2 Ab5:2'), ('Eb', 'Bb5:3 G5:3'), ('Fm', 'Ab5:2 C6:2 F6:2'), ('G', 'D6:4 B5:2'),
        ('Cm', 'Eb6:2 D6:1 C6:1 G5:2'), ('Ab', 'Ab5:2 Bb5:1 C6:1 Eb6:2'), ('Ddim', 'D6:2 C6:2 Ab5:2'), ('G', 'G5:4 -:2'),
        ('Cm', 'G5:2 Eb5:2 C5:2'), ('Bb', 'F5:2 D5:2 Bb4:2'), ('Ab', 'C5:2 Eb5:2 Ab5:2'), ('G', 'G5:3 F5:1 D5:2'),
        ('Fm', 'F5:2 Ab5:2 C6:2'), ('Cm', 'Eb6:2 C6:2 G5:2'), ('G', 'B5:2 G5:2 D5:2'), ('Cm', 'C5:4 -:2')]),
    # 雪：すんだ ベルと ゆっくりした メロディ
    'snow': dict(bpm=92, beat=8, lead='flute', lead2='bell', comp='arp', comp_voice='bell', pad=0.60, drums='', gain=0.95, echo=0.28, song=[
        ('G', 'D5:2 G5:2 B5:3 A5:1'), ('D', 'A5:4 F#5:2 D5:2'), ('Em', 'G5:2 B5:2 E6:3 D6:1'), ('C', 'C6:3 B5:1 G5:4'),
        ('G', 'B5:2 D6:2 G5:3 A5:1'), ('D', 'F#5:2 A5:2 D6:4'), ('C', 'E6:2 D6:1 C6:1 G5:2 C6:2'), ('D', 'A5:6 -:2'),
        ('Em', 'E6:3 D6:1 B5:4'), ('Bm', 'D6:3 B5:1 F#5:4'), ('C', 'C6:2 B5:1 A5:1 G5:2 E5:2'), ('G', 'D5:2 G5:2 B5:4'),
        ('Am', 'A5:2 C6:2 E6:3 C6:1'), ('D', 'D6:3 C6:1 A5:2 F#5:2'), ('G', 'B5:3 A5:1 G5:4'), ('Dsus4|D', 'G5:4 F#5:3 -:1')]),
    # 海：なみに ゆられる 3びょうし
    'sea': dict(bpm=138, beat=6, lead='ocarina', lead2='flute', comp='waltz', comp_voice='pluck', pad=0.45, drums='wave', gain=1.0, song=[
        ('F', 'C5:1 F5:1 A5:2 C6:2'), ('C', 'Bb5:2 G5:2 E5:2'), ('Dm', 'F5:1 A5:1 D6:3 C6:1'), ('Bb', 'D6:2 Bb5:2 F5:2'),
        ('F', 'A5:2 C6:2 F6:2'), ('Am', 'E6:3 C6:1 A5:2'), ('Bb', 'D6:2 C6:1 Bb5:1 F5:2'), ('C', 'G5:4 C5:2'),
        ('F', 'C5:1 F5:1 A5:2 C6:2'), ('C', 'E6:2 D6:1 C6:1 G5:2'), ('Dm', 'F6:3 E6:1 D6:2'), ('Bb', 'D6:2 C6:1 Bb5:1 D6:2'),
        ('Gm', 'Bb5:2 D6:2 G5:2'), ('C', 'C6:2 Bb5:1 G5:1 E5:2'), ('F', 'F5:4 A5:2'), ('F', 'C6:4 -:2'),
        ('Bb', 'D6:3 F6:1 D6:2'), ('C', 'E6:3 G6:1 E6:2'), ('Am', 'C6:2 E6:2 A5:2'), ('Dm', 'D6:2 A5:2 F5:2'),
        ('Gm', 'G5:1 Bb5:1 D6:2 Bb5:2'), ('C', 'C6:2 G5:2 E5:2'), ('F', 'F5:4 C5:2'), ('C7', 'E5:2 G5:2 Bb5:2')]),
    # ムサホー団の アジト：しのびあしの ベース
    'hideout': dict(bpm=126, beat=8, lead='reed', lead2='organ', comp='sneak', comp_voice='bass', pad=0.30, drums='sneak', gain=0.95, song=[
        ('Cm', '-:2 G5:1 F#5:1 G5:2 Eb5:2'), ('Cm', 'C5:3 -:1 D5:1 Eb5:1 D5:2'), ('Ab', 'C6:2 B5:1 C6:1 Ab5:2 Eb5:2'), ('G', 'D5:3 -:1 G5:2 B5:2'),
        ('Cm', '-:2 C6:1 B5:1 C6:2 G5:2'), ('Fm', 'Ab5:2 F5:1 Ab5:1 C6:4'), ('G', 'B5:2 Ab5:1 F5:1 D5:2 F5:2'), ('Cm', 'Eb5:2 C5:2 -:4'),
        ('Fm', 'F5:1 Ab5:1 C6:2 F6:2 Eb6:2'), ('Cm', 'C6:2 G5:1 Eb5:1 G5:4'), ('Ab', 'Ab5:1 C6:1 Eb6:2 C6:2 Ab5:2'), ('G', 'B5:3 D6:1 G5:4'),
        ('Fm', 'F6:2 Eb6:1 C6:1 Ab5:2 C6:2'), ('Cm', 'Eb6:2 D6:1 C6:1 G5:4'), ('Ab', 'Eb5:2 Ab5:2 C6:2 Ab5:2'), ('G', 'G5:1 Ab5:1 B5:2 D6:3 -:1')]),
    # 大宮殿：どうどうと した 行進
    'grand_palace': dict(bpm=96, beat=8, lead='brass', lead2='strings', comp='march', comp_voice='organ', pad=0.70, drums='march', gain=1.0, song=[
        ('D', 'D5:3 A5:1 A5:2 D6:2'), ('A', 'C#6:3 B5:1 A5:4'), ('Bm', 'B5:2 D6:2 F#6:3 E6:1'), ('F#m', 'C#6:4 A5:2 F#5:2'),
        ('G', 'B5:3 C#6:1 D6:2 B5:2'), ('D', 'A5:4 F#5:2 A5:2'), ('Em', 'G5:2 B5:2 E6:2 D6:2'), ('A', 'C#6:6 -:2'),
        ('D', 'D6:3 E6:1 F#6:2 D6:2'), ('A', 'E6:3 D6:1 C#6:2 A5:2'), ('Bm', 'D6:2 C#6:1 B5:1 F#5:4'), ('G', 'G5:2 B5:2 D6:4'),
        ('Em', 'E6:2 D6:1 B5:1 G5:4'), ('D', 'F#5:2 A5:2 D6:2 F#6:2'), ('A7', 'E6:3 D6:1 C#6:2 E6:2'), ('D|A', 'D6:4 -:2 A5:2')]),
    # 宮殿の 主・幹部・ライバル
    'battle_master': dict(bpm=160, beat=8, lead='lead', lead2='strings', comp='battle', comp_voice='bass', pad=0.42, drums='rock', gain=1.0, song=[
        ('Am', 'A5:1 -:1 A5:1 B5:1 C6:2 B5:1 A5:1'), ('F', 'A5:2 F5:1 A5:1 C6:4'), ('G', 'B5:1 -:1 B5:1 C6:1 D6:2 C6:1 B5:1'), ('Em', 'B5:2 G5:1 B5:1 E6:4'),
        ('Am', 'E6:2 D6:1 C6:1 A5:2 C6:2'), ('F', 'C6:2 A5:1 C6:1 F6:3 E6:1'), ('Dm', 'D6:2 F6:1 D6:1 A5:2 D6:2'), ('E', 'E6:2 D6:1 B5:1 G#5:4'),
        ('F', 'A5:1 C6:1 F6:2 E6:1 C6:1 A5:2'), ('G', 'B5:1 D6:1 G6:2 F6:1 D6:1 B5:2'), ('Em', 'G5:1 B5:1 E6:2 D6:1 B5:1 G5:2'), ('Am', 'A5:2 E5:2 A5:2 C6:2'),
        ('F', 'C6:3 A5:1 F5:2 A5:2'), ('G', 'D6:3 B5:1 G5:2 B5:2'), ('Am', 'C6:1 B5:1 A5:2 E6:4'), ('E', 'D6:1 C6:1 B5:2 G#5:2 B5:2'),
        ('Dm', 'D6:3 E6:1 F6:2 D6:2'), ('Am', 'C6:3 D6:1 E6:2 C6:2'), ('Bdim', 'B5:2 D6:2 F6:2 D6:2'), ('E', 'E6:3 F6:1 E6:2 D6:2'),
        ('Dm', 'F6:2 E6:1 D6:1 A5:2 F5:2'), ('Am', 'E6:2 C6:1 A5:1 E5:4'), ('F', 'F5:1 A5:1 C6:1 F6:1 E6:2 C6:2'), ('E', 'B5:1 E6:1 G#6:2 E6:2 -:2')]),
    # 四柱・統率者：いちばん もえる 曲
    'battle_champion': dict(bpm=172, beat=8, lead='brass', lead2='lead', comp='gallop', comp_voice='bass', pad=0.55, drums='rock2', gain=1.0, song=[
        ('Dm', 'D5:1 F5:1 A5:1 D6:1 C6:2 A5:2'), ('Bb', 'Bb5:2 D6:1 Bb5:1 F5:4'), ('C', 'E5:1 G5:1 C6:1 E6:1 D6:2 C6:2'), ('A', 'C#6:2 E6:1 C#6:1 A5:4'),
        ('Dm', 'F6:2 E6:1 D6:1 A5:2 D6:2'), ('Bb', 'D6:1 C6:1 Bb5:2 F5:2 Bb5:2'), ('Gm', 'G5:1 Bb5:1 D6:2 G6:2 F6:2'), ('A', 'E6:3 D6:1 C#6:4'),
        ('Bb', 'D6:3 F6:1 D6:2 Bb5:2'), ('C', 'E6:3 G6:1 E6:2 C6:2'), ('Am', 'C6:2 E6:2 A6:3 G6:1'), ('Dm', 'F6:2 E6:1 D6:1 A5:4'),
        ('Bb', 'Bb5:1 D6:1 F6:2 D6:1 F6:1 Bb5:2'), ('C', 'C6:1 E6:1 G6:2 E6:1 G6:1 C6:2'), ('A', 'E6:2 C#6:1 E6:1 A6:4'), ('A', 'G6:1 F6:1 E6:2 C#6:2 A5:2'),
        ('Gm', 'G5:2 Bb5:1 D6:1 G6:4'), ('C', 'G6:2 E6:1 C6:1 G5:4'), ('F', 'A5:2 C6:1 F6:1 A6:4'), ('Bb', 'F6:2 D6:1 Bb5:1 F5:4'),
        ('Gm', 'Bb5:2 D6:2 G6:2 D6:2'), ('Edim', 'E6:2 G6:2 Bb6:2 G6:2'), ('A', 'A6:3 G6:1 E6:2 C#6:2'), ('A7', 'E6:1 C#6:1 A5:2 G5:2 E5:2')]),
    # 伝説の モンスター：うたごえと ふしぎな ひびき
    'battle_legend': dict(bpm=150, beat=8, lead='choir', lead2='bell', comp='battle', comp_voice='bass', pad=0.70, drums='taiko', gain=1.0, echo=0.18, song=[
        ('Em', 'E5:2 B5:4 A5:1 G5:1'), ('C', 'G5:4 E5:2 G5:2'), ('Am', 'A5:2 C6:4 B5:1 A5:1'), ('B', 'B5:4 F#5:2 D#5:2'),
        ('Em', 'E6:2 D6:1 B5:1 G5:2 B5:2'), ('C', 'C6:3 B5:1 G5:4'), ('F', 'A5:2 C6:2 F6:3 E6:1'), ('B', 'D#6:4 B5:4'),
        ('G', 'D6:3 B5:1 G5:2 B5:2'), ('D', 'A5:3 F#5:1 D5:2 A5:2'), ('Em', 'G5:2 B5:2 E6:4'), ('C', 'E6:2 D6:1 C6:1 G5:4'),
        ('Am', 'C6:2 E6:2 A5:2 C6:2'), ('F', 'F6:3 E6:1 C6:2 A5:2'), ('Bsus4', 'E6:4 B5:4'), ('B', 'D#6:4 F#6:2 -:2'),
        ('Em', 'E5:1 G5:1 B5:1 E6:1 D6:2 B5:2'), ('Bb', 'D6:2 Bb5:2 F5:4'), ('C', 'C6:2 E6:2 G6:3 E6:1'), ('Am', 'E6:2 C6:2 A5:4'),
        ('F', 'A5:1 C6:1 F6:2 E6:2 C6:2'), ('Em', 'B5:2 G5:2 E5:4'), ('F', 'F5:2 A5:2 C6:2 F6:2'), ('B', 'D#6:3 E6:1 F#6:2 B5:2')]),
    # ======== ストーリーの 曲（台本の @bgm。どの 場面で 鳴るかは Tools/make_story_bgm.py） ========
    # ムサホー団の したっぱ：わるだくみの まぬけな 行進
    'ev_musaho': dict(bpm=132, beat=8, lead='reed', lead2='pizz', comp='oompah', comp_voice='pizz', pad=0.22, drums='comic', gain=0.92, song=[
        ('Gm', 'G5:1 -:1 G5:1 A5:1 Bb5:2 A5:1 G5:1'), ('D7', 'F#5:2 D5:1 F#5:1 A5:4'), ('Gm', 'Bb5:1 -:1 Bb5:1 C6:1 D6:2 C6:1 Bb5:1'), ('D', 'A5:2 F#5:1 A5:1 D6:3 -:1'),
        ('Eb', 'Eb6:2 D6:1 C6:1 Bb5:2 G5:2'), ('Cm', 'C6:2 Bb5:1 A5:1 G5:2 Eb5:2'), ('D7', 'F#5:1 G5:1 A5:1 C6:1 Bb5:2 A5:2'), ('Gm', 'G5:2 D5:2 G5:2 -:2'),
        ('Cm', 'G5:1 C6:1 Eb6:2 D6:1 C6:1 G5:2'), ('Gm', 'Bb5:1 D6:1 G6:2 F6:1 D6:1 Bb5:2'), ('Eb', 'G5:1 Bb5:1 Eb6:2 D6:2 Bb5:2'), ('D', 'A5:3 F#5:1 D5:4'),
        ('Cm', 'Eb6:1 -:1 Eb6:1 D6:1 C6:2 G5:2'), ('Gm', 'D6:1 -:1 D6:1 C6:1 Bb5:2 G5:2'), ('A7', 'C#6:2 E6:1 C#6:1 A5:2 G5:2'), ('D7', 'F#5:2 A5:2 C6:2 D6:1 -:1')]),
    # ガサツ：のっしのっしと 歩く ふとい ラッパ
    'ev_gasatsu': dict(bpm=104, beat=8, lead='brass', lead2='reed', comp='oompah', comp_voice='brass', pad=0.25, drums='stomp', gain=0.95, song=[
        ('Cm', 'C5:2 C5:1 Eb5:1 G5:2 Eb5:2'), ('Cm', 'C5:2 C5:1 Eb5:1 F#5:4'), ('Fm', 'F5:2 F5:1 Ab5:1 C6:2 Ab5:2'), ('G', 'G5:2 F5:1 D5:1 B4:4'),
        ('Cm', 'C5:2 C5:1 Eb5:1 G5:2 C6:2'), ('Ab', 'C6:2 Ab5:1 C6:1 Eb6:4'), ('G', 'D6:2 B5:1 G5:1 F5:2 D5:2'), ('Cm', 'C5:2 G4:2 C5:2 -:2'),
        ('Fm', 'Ab5:3 G5:1 F5:2 C5:2'), ('Cm', 'G5:3 F5:1 Eb5:2 C5:2'), ('Db', 'F5:3 Eb5:1 Db5:2 F5:2'), ('G', 'G5:2 G5:2 B5:4')]),
    # ズボラ：あくびの でる ゆっくり ワルツ（3びょうし）
    'ev_zubora': dict(bpm=84, beat=6, lead='ocarina', lead2='music_box', comp='waltz', comp_voice='pluck', pad=0.50, drums='', gain=0.88, echo=0.22, song=[
        ('F', 'C6:3 A5:3'), ('Dm', 'A5:2 F5:4'), ('Bb', 'Bb5:3 D6:3'), ('C', 'C6:4 -:2'),
        ('F', 'A5:3 F5:3'), ('Dm', 'D5:2 F5:4'), ('Gm', 'G5:2 Bb5:2 A5:2'), ('C', 'G5:4 -:2'),
        ('Am', 'C6:3 E6:3'), ('Dm', 'D6:2 A5:4'), ('Gm', 'Bb5:2 A5:2 G5:2'), ('C7', 'E5:4 -:2'),
        ('F', 'F5:2 A5:2 C6:2'), ('Bb', 'D6:4 Bb5:2'), ('Gm|C', 'Bb5:3 G5:3'), ('F', 'F5:4 -:2')]),
    # ヴァンダル：おごそかで さびしい オルガン
    'ev_vandal': dict(bpm=76, beat=8, lead='organ', lead2='strings', comp='hold', comp_voice='organ', pad=0.75, drums='doom', gain=0.95, echo=0.32, song=[
        ('Bm', 'F#5:4 B5:3 C#6:1'), ('G', 'D6:4 B5:4'), ('Em', 'E6:3 D6:1 B5:2 G5:2'), ('F#', 'A#5:6 -:2'),
        ('Bm', 'D6:3 C#6:1 B5:2 F#5:2'), ('G', 'G5:2 B5:2 D6:4'), ('A', 'C#6:3 D6:1 E6:2 C#6:2'), ('D', 'D6:4 A5:4'),
        ('Em', 'G5:2 B5:2 E6:3 F#6:1'), ('Bm', 'F#6:3 E6:1 D6:4'), ('C', 'E6:3 D6:1 C6:2 G5:2'), ('F#', 'C#6:4 A#5:4'),
        ('G', 'B5:3 D6:1 G6:4'), ('D', 'F#6:3 E6:1 D6:2 A5:2'), ('Em', 'G5:2 B5:2 E6:2 D6:2'), ('F#7', 'C#6:3 A#5:1 F#5:4')]),
    # セバス：きちょうめんで はりきった チェンバロ
    'ev_sebas': dict(bpm=132, beat=8, lead='harpsi', lead2='flute', comp='alberti', comp_voice='pizz', pad=0.30, drums='light', gain=0.95, song=[
        ('G', 'D5:1 G5:1 B5:2 A5:1 G5:1 B5:2'), ('D', 'A5:1 F#5:1 D5:2 A5:2 C6:2'), ('Em', 'B5:2 G5:1 B5:1 E6:2 D6:2'), ('C', 'C6:1 B5:1 A5:1 G5:1 E5:4'),
        ('Am', 'A5:1 C6:1 E6:2 D6:1 C6:1 A5:2'), ('D', 'F#5:1 A5:1 D6:2 C6:2 A5:2'), ('G', 'B5:2 D6:2 G6:3 F#6:1'), ('D', 'D6:4 A5:2 -:2'),
        ('Em', 'E6:3 D6:1 B5:2 G5:2'), ('Bm', 'D6:3 C#6:1 B5:2 F#5:2'), ('C', 'E6:2 D6:1 C6:1 G5:2 C6:2'), ('G', 'B5:2 A5:1 G5:1 D5:4'),
        ('Am', 'C6:1 E6:1 A6:2 G6:1 E6:1 C6:2'), ('D7', 'D6:1 F#6:1 A6:2 F#6:2 C6:2'), ('G', 'B5:1 D6:1 G6:2 D6:2 B5:2'), ('D', 'A5:4 D5:2 -:2')]),
    # たいへん！：ひめい・地ひびき
    'ev_crisis': dict(bpm=152, beat=8, lead='strings', lead2='brass', comp='pulse', comp_voice='bass', pad=0.40, drums='crisis', gain=0.95, song=[
        ('Dm', 'A5:1 -:1 A5:1 Bb5:1 A5:4'), ('Dm', 'D6:1 -:1 D6:1 C#6:1 D6:4'), ('Bb', 'F6:2 E6:1 D6:1 Bb5:4'), ('A', 'C#6:2 E6:2 A5:4'),
        ('Dm', 'A5:1 D6:1 F6:2 E6:1 D6:1 A5:2'), ('Gm', 'Bb5:1 D6:1 G6:2 F6:1 D6:1 Bb5:2'), ('Eb', 'G6:3 F6:1 Eb6:2 Bb5:2'), ('A', 'A5:2 C#6:2 E6:4'),
        ('Gm', 'G5:1 -:1 G5:1 A5:1 Bb5:2 D6:2'), ('Dm', 'A5:1 -:1 A5:1 D6:1 F6:4'), ('Edim', 'E6:2 G6:2 Bb5:2 E6:2'), ('A', 'C#6:3 D6:1 E6:2 -:2')]),
    # ふしぎな けはい：伝説の モンスターの まえぶれ・なぞ
    'ev_mystery': dict(bpm=80, beat=8, lead='bell', lead2='choir', comp='drip', comp_voice='music_box', pad=0.90, drums='', gain=0.88, echo=0.42, song=[
        ('Am', 'E5:2 B5:2 A5:4'), ('F', 'C6:3 B5:1 A5:4'), ('Dm', 'F5:2 A5:2 E6:4'), ('E', 'D6:2 B5:2 G#5:4'),
        ('Am', 'A5:2 E6:2 D6:3 C6:1'), ('G', 'B5:4 D6:4'), ('F', 'C6:2 A5:2 F5:4'), ('Esus4|E', 'A5:4 G#5:4'),
        ('C', 'G5:2 C6:2 E6:4'), ('G', 'D6:3 B5:1 G5:4'), ('Bb', 'F6:3 D6:1 Bb5:4'), ('E', 'B5:4 E5:2 -:2')]),
    # やさしい きもち：なかよし・おれい・わかれ
    'ev_tender': dict(bpm=82, beat=8, lead='flute', lead2='strings', comp='arp', comp_voice='music_box', pad=0.65, drums='', gain=0.88, echo=0.26, song=[
        ('F', 'A5:2 C6:2 F6:3 E6:1'), ('C', 'D6:1 C6:1 G5:2 C6:4'), ('Dm', 'A5:2 D6:2 F6:2 E6:1 D6:1'), ('Am', 'C6:4 A5:4'),
        ('Bb', 'Bb5:2 D6:2 C6:2 Bb5:2'), ('F', 'A5:3 G5:1 F5:4'), ('Gm', 'G5:2 Bb5:2 D6:3 C6:1'), ('C', 'C6:6 -:2'),
        ('F', 'A5:2 C6:2 F6:3 G6:1'), ('C', 'E6:3 D6:1 C6:4'), ('Dm', 'D6:2 F6:2 A6:3 G6:1'), ('Am', 'E6:4 C6:4'),
        ('Bb', 'D6:3 F6:1 D6:2 Bb5:2'), ('F|Dm', 'C6:2 A5:2 F5:2 A5:2'), ('Gm|C', 'Bb5:2 A5:2 G5:2 E5:2'), ('F', 'F5:6 -:2')]),
    # ゆめ：ねむりと めざめの オルゴール（3びょうし）
    'ev_dream': dict(bpm=96, beat=6, lead='music_box', lead2='ocarina', comp='arp', comp_voice='bell', pad=0.60, drums='', gain=0.85, echo=0.36, song=[
        ('C', 'E5:2 G5:2 C6:2'), ('Am', 'B5:2 A5:4'), ('F', 'A5:2 C6:2 E6:2'), ('G', 'D6:4 -:2'),
        ('Em', 'B5:2 G5:2 E6:2'), ('Am', 'C6:4 A5:2'), ('Dm', 'F5:2 A5:2 C6:2'), ('G', 'B5:4 -:2'),
        ('F', 'C6:2 A5:2 F6:2'), ('Em', 'E6:3 D6:1 B5:2'), ('Dm', 'D6:2 C6:2 A5:2'), ('G7', 'G5:2 B5:2 D6:2'),
        ('C', 'E6:4 D6:2'), ('F', 'C6:2 A5:2 F5:2'), ('G', 'G5:2 A5:2 B5:2'), ('C', 'C6:4 -:2')]),
    # どたばた・ほのぼの
    'ev_comical': dict(bpm=122, beat=8, lead='pluck', lead2='reed', comp='oompah', comp_voice='pizz', pad=0.20, drums='comic', gain=0.92, song=[
        ('C', 'C5:1 E5:1 G5:1 E5:1 A5:2 G5:2'), ('G', 'F5:1 D5:1 B4:1 D5:1 G5:2 -:2'), ('C', 'E5:1 G5:1 C6:1 G5:1 D6:2 C6:2'), ('G', 'B5:1 A5:1 G5:1 F5:1 D5:2 -:2'),
        ('F', 'A5:1 C6:1 F6:2 E6:1 D6:1 C6:2'), ('C', 'G5:1 C6:1 E6:2 D6:1 C6:1 G5:2'), ('D7', 'F#5:1 A5:1 C6:1 A5:1 D6:2 F#5:2'), ('G', 'G5:2 B5:1 D6:1 G6:2 -:2'),
        ('Am', 'C6:1 -:1 C6:1 B5:1 A5:2 E5:2'), ('Em', 'B5:1 -:1 B5:1 A5:1 G5:2 E5:2'), ('F', 'A5:1 G5:1 F5:1 A5:1 C6:2 A5:2'), ('C', 'G5:2 E5:2 C5:2 -:2'),
        ('Dm', 'D5:1 F5:1 A5:1 D6:1 C6:2 A5:2'), ('G', 'B5:1 D6:1 F6:1 D6:1 B5:2 G5:2'), ('C', 'C6:1 G5:1 E5:1 G5:1 C6:2 E6:2'), ('G|C', 'D6:1 B5:1 G5:1 B5:1 C6:2 -:2')]),
    # はかせ：たびだちの わくわく
    'ev_hakase': dict(bpm=112, beat=8, lead='flute', lead2='pluck', comp='pop', comp_voice='pluck', pad=0.42, drums='light', gain=0.95, song=[
        ('D', 'F#5:2 A5:1 D6:1 C#6:2 A5:2'), ('G', 'B5:2 A5:1 G5:1 D5:4'), ('Em', 'G5:2 B5:1 E6:1 D6:2 B5:2'), ('A', 'C#6:3 B5:1 A5:2 -:2'),
        ('D', 'D6:2 F#6:1 E6:1 D6:2 A5:2'), ('Bm', 'B5:2 D6:1 C#6:1 B5:2 F#5:2'), ('G', 'G5:1 A5:1 B5:2 D6:2 E6:2'), ('A', 'E6:4 C#6:2 A5:2'),
        ('G', 'D6:3 B5:1 G5:2 B5:2'), ('F#m', 'C#6:3 A5:1 F#5:2 A5:2'), ('Em', 'B5:2 G5:1 B5:1 E6:4'), ('A', 'E6:1 D6:1 C#6:2 B5:1 A5:1 G5:2'),
        ('D', 'F#6:3 E6:1 D6:2 A5:2'), ('G', 'B5:2 D6:2 G5:4'), ('Em|A', 'G5:2 B5:2 C#6:2 E6:2'), ('D', 'D6:4 A5:2 -:2')]),
    # おにがみ ラセツ：くらい うたごえと 大だいこ
    'ev_rasetsu': dict(bpm=70, beat=8, lead='choir', lead2='organ', comp='hold', comp_voice='bass', pad=0.85, drums='doom', gain=1.0, echo=0.36, song=[
        ('Cm', 'C5:4 Db5:2 C5:2'), ('Cm', 'G5:4 F#5:4'), ('Ab', 'Ab5:4 G5:2 Eb5:2'), ('G', 'D5:4 B4:4'),
        ('Cm', 'Eb5:3 D5:1 C5:2 G5:2'), ('Db', 'Ab5:4 F5:4'), ('Fm', 'C6:3 Ab5:1 F5:2 Ab5:2'), ('G', 'G5:4 F5:2 D5:2'),
        ('Cm', 'C6:4 Db6:2 C6:2'), ('F#dim', 'C6:3 A5:1 F#5:4'), ('Db', 'F5:2 Ab5:2 Db6:4'), ('G', 'B5:4 G5:4')]),
    # やった！：ロザリオ・だいじな ものを てにいれた・かいけつ
    'ev_triumph': dict(bpm=120, beat=8, lead='brass', lead2='strings', comp='march', comp_voice='strings', pad=0.55, drums='march', gain=0.95, song=[
        ('C', 'G5:2 G5:1 A5:1 G5:2 C6:2'), ('F', 'A5:2 C6:2 F6:3 E6:1'), ('G', 'D6:2 B5:1 D6:1 G6:4'), ('C', 'E6:3 D6:1 C6:2 G5:2'),
        ('Am', 'C6:2 B5:1 C6:1 E6:2 A5:2'), ('F', 'F5:1 A5:1 C6:2 A5:2 F6:2'), ('Dm|G', 'D6:2 F6:2 E6:1 D6:1 B5:2'), ('C', 'C6:6 -:2'),
        ('F', 'A5:3 C6:1 F6:2 C6:2'), ('Em', 'B5:3 G5:1 E6:4'), ('Dm', 'D6:2 C6:1 D6:1 F6:2 A5:2'), ('G', 'B5:2 D6:2 G6:4'),
        ('Ab', 'C6:2 Eb6:2 Ab6:3 G6:1'), ('Bb', 'D6:2 F6:2 Bb6:2 A6:1 G6:1'), ('C', 'G6:4 E6:2 C6:2'), ('G', 'D6:4 G5:2 -:2')]),
    # 主人公の 配信：あかるく かわいい ポップス
    'ev_stream': dict(bpm=138, beat=8, lead='ocarina', lead2='bell', comp='pop', comp_voice='pluck', pad=0.40, drums='pop', gain=0.92, song=[
        ('A', 'E5:1 A5:1 C#6:2 B5:1 A5:1 C#6:2'), ('E', 'B5:1 G#5:1 E5:2 B5:2 D6:1 C#6:1'), ('F#m', 'C#6:2 A5:1 C#6:1 F#6:2 E6:2'), ('D', 'D6:1 C#6:1 B5:1 A5:1 F#5:2 A5:2'),
        ('A', 'E5:1 A5:1 C#6:2 E6:2 C#6:2'), ('E', 'D6:2 B5:1 G#5:1 B5:4'), ('D|E', 'F#5:1 A5:1 D6:2 B5:1 D6:1 E6:2'), ('A', 'C#6:4 A5:2 -:2'),
        ('D', 'F#6:3 E6:1 D6:2 A5:2'), ('E', 'G#6:3 F#6:1 E6:2 B5:2'), ('C#m', 'E6:2 C#6:1 E6:1 G#6:2 E6:2'), ('F#m', 'F#6:2 C#6:2 A5:4'),
        ('Bm', 'B5:1 D6:1 F#6:2 E6:1 D6:1 B5:2'), ('E', 'G#5:1 B5:1 E6:2 D6:1 B5:1 G#5:2'), ('A', 'A5:1 C#6:1 E6:2 A6:2 E6:2'), ('E', 'B5:4 E5:2 -:2')]),
}


def midi(name):
    n = NOTE[name[0]]
    i = 1
    while name[i] in '#b':
        n += 1 if name[i] == '#' else -1
        i += 1
    return n + 12 * (int(name[i:]) + 1)


def chord(name):
    i = 2 if len(name) > 1 and name[1] in '#b' else 1
    return (NOTE[name[0]] + (name[1:i] == '#') - (name[1:i] == 'b')) % 12, QUAL[name[i:]]


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12.0)


def adsr(n, a, d, s, r):
    """n サンプル おさえて、r びょう のこる"""
    total = n + int(r * SR)
    t = np.arange(total) / SR
    e = np.minimum(1.0, t / max(a, 1e-4)) * (s + (1 - s) * np.exp(-np.maximum(0, t - a) / max(d, 1e-4)))
    rel = np.ones(total)
    k = np.arange(total - n) / max(1, total - n)
    rel[n:] = (1 - k) ** 2
    return e * rel


def harm(ph, amps):
    return sum(a * np.sin(2 * np.pi * ph * (i + 1)) for i, a in enumerate(amps) if a)


SAW = [1 / k for k in range(1, 12)]
SQ = [1 / k if k % 2 else 0 for k in range(1, 14)]


def voice(kind, m, dur, rng):
    f = hz(m)
    n = max(64, int(dur * SR))
    #          立ち上がり 減衰  のこり はなし  ビブラート
    spec = {'flute': (0.05, 0.4, 0.75, 0.14, 0.006), 'ocarina': (0.04, 0.4, 0.8, 0.12, 0.007), 'reed': (0.03, 0.3, 0.75, 0.10, 0.007),
            'brass': (0.03, 0.25, 0.72, 0.12, 0.004), 'strings': (0.09, 0.5, 0.85, 0.22, 0.005), 'choir': (0.10, 0.6, 0.85, 0.30, 0.006),
            'organ': (0.015, 0.4, 0.8, 0.10, 0.0), 'lead': (0.008, 0.3, 0.7, 0.09, 0.006), 'harpsi': (0.002, 0.28, 0.0, 0.10, 0.0),
            'pluck': (0.002, 0.22, 0.0, 0.10, 0.0), 'pizz': (0.002, 0.13, 0.0, 0.06, 0.0), 'bell': (0.002, 0.75, 0.0, 0.9, 0.0),
            'music_box': (0.001, 0.5, 0.0, 0.6, 0.0), 'bass': (0.005, 0.25, 0.55, 0.05, 0.0)}[kind]
    e = adsr(n, *spec[:4])
    t = np.arange(len(e)) / SR
    vib = spec[4] * np.clip((t - 0.18) / 0.25, 0, 1) * np.sin(2 * np.pi * 5.6 * t)
    ph = np.cumsum(f * (1 + vib)) / SR
    top = max(1, int(SR * 0.45 / f))                        # おりかえし雑音を ふせぐ

    def w(amps):
        return harm(ph, amps[:top])
    if kind == 'flute':
        x = w([1, 0.35, 0.12, 0.05]) + 0.03 * rng.standard_normal(len(e)) * np.exp(-t * 6)
    elif kind == 'ocarina':
        x = w([1, 0.10, 0.16])
    elif kind == 'reed':
        x = w([0.7, 0.5, 0.75, 0.35, 0.4, 0.2, 0.15, 0.08]) * 0.62
    elif kind == 'brass':
        bright = np.exp(-t * 3)
        x = w([0.9, 0.7, 0.5]) * 0.62 + bright * w([0, 0, 0, 0.4, 0.3, 0.22, 0.14, 0.1]) * 0.7
    elif kind == 'strings':
        x = 0.36 * (harm(ph, SAW[:min(top, 8)]) + harm(ph * 1.004 + 0.3, SAW[:min(top, 8)]) * 0.9)
    elif kind == 'choir':
        x = 0.5 * (w([1, 0.55, 0.28, 0.30, 0.10]) + harm(ph * 1.005 + 0.4, [0.8, 0.4, 0.2][:top]))
    elif kind == 'organ':
        x = w([0.8, 0.5, 0.25, 0.3, 0, 0.12, 0, 0.12]) * 0.6
    elif kind == 'lead':
        x = 0.42 * (harm(ph, SQ[:top]) + 0.8 * harm(ph * 1.003, SAW[:top]))
    elif kind == 'harpsi':
        x = 0.5 * w([0.8, 0.7, 0.6, 0.45, 0.4, 0.3, 0.2, 0.15, 0.1])
    elif kind == 'pluck':
        x = w([1, 0.45, 0.25, 0.1]) * 0.8
    elif kind == 'pizz':
        x = w([1, 0.5, 0.2]) * 0.9
    elif kind == 'bell':
        x = np.sin(2 * np.pi * ph) + 0.4 * np.exp(-t * 4) * np.sin(2 * np.pi * ph * 2.76) + 0.22 * np.exp(-t * 7) * np.sin(2 * np.pi * ph * 5.4) * (f * 5.4 < SR * 0.45)
        x *= 0.6
    elif kind == 'music_box':
        x = 0.6 * (np.sin(2 * np.pi * ph) + 0.35 * np.exp(-t * 9) * np.sin(2 * np.pi * ph * 4.0) + 0.2 * np.sin(2 * np.pi * ph * 2))
    else:   # bass
        x = 0.8 * w([1, 0.5, 0.3, 0.16, 0.08])
    return x * e


def lp(x, cut):
    a = np.exp(-2 * np.pi * cut / SR)
    k = np.arange(300)
    return np.convolve(x, (1 - a) * a ** k)[:len(x)]


def drum(kind, rng):
    if kind == 'kick':
        t = np.arange(int(0.22 * SR)) / SR
        return np.sin(2 * np.pi * (48 * t + 5.0 * (1 - np.exp(-t * 34)))) * np.exp(-t * 15)
    if kind == 'snare':
        t = np.arange(int(0.20 * SR)) / SR
        return (0.6 * rng.standard_normal(len(t)) * np.exp(-t * 20) + 0.5 * np.sin(2 * np.pi * 190 * t) * np.exp(-t * 26)) * 0.7
    if kind == 'hat':
        t = np.arange(int(0.06 * SR)) / SR
        x = rng.standard_normal(len(t))
        return (x - lp(x, 6000)) * np.exp(-t * 80) * 0.5
    if kind == 'taiko':
        t = np.arange(int(0.5 * SR)) / SR
        return (np.sin(2 * np.pi * (62 * t + 1.6 * (1 - np.exp(-t * 25)))) + 0.25 * lp(rng.standard_normal(len(t)), 900) * np.exp(-t * 18)) * np.exp(-t * 7)
    if kind == 'tom':
        t = np.arange(int(0.25 * SR)) / SR
        return np.sin(2 * np.pi * (130 * t + 1.0 * (1 - np.exp(-t * 30)))) * np.exp(-t * 14)
    if kind == 'rim':
        t = np.arange(int(0.05 * SR)) / SR
        return np.sin(2 * np.pi * 900 * t) * np.exp(-t * 90) * 0.6
    if kind == 'crash':
        t = np.arange(int(1.1 * SR)) / SR
        x = rng.standard_normal(len(t))
        return (x - lp(x, 4000)) * np.exp(-t * 4) * 0.45
    t = np.arange(int(1.6 * SR)) / SR            # wave：なみの おと
    return lp(rng.standard_normal(len(t)), 1200) * np.sin(np.pi * np.minimum(1, t / 1.6)) ** 2 * 1.2


# たいこ：8ぶ音符ごと（大文字 k=キック s=スネア h=ハット t=たいこ m=タム r=リム。かさねる ときは くっつける）
DRUMS = {
    'light': ['h', '.', 'r', '.', 'h', '.', 'r', 'h'], 'desert': ['t', '.', 'r', 'm', '.', 'm', 'r', '.'],
    'sneak': ['k', '.', 'r', 'h', 'k', '.', 'r', 'h'], 'march': ['t', '.', 's', '.', 't', 'r', 's', 's'],
    'rock': ['kh', 'h', 'sh', 'h', 'kh', 'kh', 'sh', 'h'], 'rock2': ['kh', 'kh', 'sh', 'kh', 'kh', 'kh', 'sh', 'sh'],
    'taiko': ['t', '.', 'hm', 't', '.', 'm', 't', 'm'],
    'comic': ['k', '.', 'r', '.', 'k', 'r', 'r', '.'], 'stomp': ['t', '.', 's', '.', 't', 't', 's', '.'], 'doom': ['t', '.', '.', '.', 't', '.', '.', 't'],
    'crisis': ['t', 'h', 'h', 't', 'sh', 'h', 't', 'h'], 'pop': ['kh', 'h', 'sh', 'h', 'k', 'kh', 'sh', 'h'],
}
DNAME = {'k': ('kick', 0.95), 's': ('snare', 0.55), 'h': ('hat', 0.35), 't': ('taiko', 0.95), 'm': ('tom', 0.45), 'r': ('rim', 0.28)}


def render(name):
    S = SONGS[name]
    rng = np.random.default_rng(zlib.crc32(name.encode()))
    step = 60.0 / S['bpm'] / 2                                 # 8ぶ音符の 長さ
    beat = S['beat']
    bars = len(S['song'])
    total = int(round(bars * beat * step * SR))
    L, R = np.zeros(total), np.zeros(total)

    def put(x, at, vol, pan=0.0):
        # はみだした ところは はじめに まわす（くりかえしが きれいに つながる）
        i = int(round(at * SR)) % total
        while len(x):
            k = min(len(x), total - i)
            L[i:i + k] += x[:k] * vol * (1 - max(0, pan))
            R[i:i + k] += x[:k] * vol * (1 + min(0, pan))
            x = x[k:]
            i = 0

    cache = {}

    def play(kind, m, at, dur, vol, pan=0.0):
        key = (kind, m, round(dur, 4))
        if key not in cache:
            cache[key] = voice(kind, m, dur, rng)
        put(cache[key], at, vol, pan)

    hits = {k: drum(k, rng) for k in ('kick', 'snare', 'hat', 'taiko', 'tom', 'rim', 'crash', 'wave')}
    for b, (ch, mel) in enumerate(S['song']):
        t0 = b * beat * step
        half = ch.split('|')
        seg = [chord(c) for c in half]
        span = beat // len(seg)

        def at_step(s):
            return seg[min(len(seg) - 1, s // span)]

        # メロディ（後半は 2つめの 楽器が 下で ハモる）
        s = 0
        second = b >= bars // 2
        for tok in mel.split():
            nm, ln = tok.split(':')
            ln = int(ln)
            if nm != '-':
                m = midi(nm)
                d = ln * step * 0.94
                play(S['lead'], m, t0 + s * step, d, 0.30, -0.08)
                root, q = at_step(s)
                if second:
                    low = max((k for k in range(m - 9, m - 2) if (k - root) % 12 in [v % 12 for v in q]), default=m - 12)
                    play(S['lead2'], low, t0 + s * step, d, 0.13, 0.35)
            s += ln
        assert s == beat, (name, b, s)

        # ばんそう
        for si, (root, q) in enumerate(seg):
            base = 36 + root if root < 8 else 24 + root                 # ベース
            tones = sorted((48 + (root + v) % 12 + (12 if (root + v) % 12 < 4 else 0)) for v in q[:4])
            ts = t0 + si * span * step
            ln = span * step
            if S['pad']:
                for k, m in enumerate(tones):
                    play('choir' if S['lead'] in ('choir', 'bell') else 'strings', m, ts, ln, 0.075 * S['pad'], (-0.5, 0.0, 0.5, 0.2)[k % 4])
            c, cv = S['comp'], S['comp_voice']
            up = [m + 12 for m in tones]
            for i in range(span):
                at = ts + i * step
                if c == 'alberti':
                    play(cv, up[[0, 2, 1, 2][i % 4] % len(up)], at, step * 0.9, 0.12, 0.25)
                    if i % 4 == 0:
                        play('bass', base + (0 if i % 8 == 0 else 7), at, step * 3.2, 0.26)
                elif c == 'arp':
                    play(cv, up[i % len(up)] + (12 if i % 8 >= 4 else 0), at, step, 0.085, 0.4 if i % 2 else -0.4)
                    if i == 0:
                        play('bass', base, at, step * 7, 0.22)
                elif c == 'drip':
                    if i in (2, 5):
                        play(cv, up[(i + b) % len(up)] + 12, at, step, 0.07, 0.6 if i == 2 else -0.6)
                    if i == 0:
                        play('bass', base, at, step * 7.5, 0.26)
                elif c == 'ostinato':
                    if i % 8 in (0, 3, 4, 6):
                        play(cv, [base + 24, base + 31, base + 24, base + 36][[0, 3, 4, 6].index(i % 8)], at, step * 0.9, 0.13, 0.3)
                    if i % 4 == 0:
                        play('bass', base, at, step * 2.5, 0.28)
                elif c == 'waltz':
                    if i == 0:
                        play('bass', base, at, step * 2.4, 0.28)
                    elif i % 2 == 0:
                        for m in up:
                            play(cv, m, at, step * 0.9, 0.07, 0.3)
                elif c == 'sneak':
                    walk = [0, None, 7, None, 12, 7, 6, 7]
                    if walk[i % 8] is not None:
                        play(cv, base + walk[i % 8], at, step * 0.6, 0.32)
                    if i % 4 == 2:
                        for m in up:
                            play('pizz', m, at, step * 0.5, 0.06, 0.4)
                elif c == 'march':
                    if i % 2 == 0:
                        play('bass', base + (0 if i % 4 == 0 else 7), at, step * 1.6, 0.28)
                        for m in up:
                            play(cv, m, at, step * 0.8, 0.05, 0.2)
                elif c == 'oompah':                     # ブン・チャッ・ブン・チャッ
                    if i % 4 == 0:
                        play('bass', base + (0 if i % 8 == 0 else 7), at, step * 1.5, 0.30)
                    elif i % 4 == 2:
                        for m in tones:
                            play(cv, m + (0 if cv == 'brass' else 12), at, step * 0.8, 0.055 if cv == 'brass' else 0.09, 0.3)
                elif c == 'hold':                       # ながく のばす ひくい 音
                    if i % 4 == 0:
                        play('bass', base, at, step * 3.8, 0.26)
                        for m in tones[:3]:
                            play(cv, m, at, step * 3.8, 0.05, -0.3)
                elif c == 'pulse':                      # せきたてる きざみ
                    play(cv, base + (12 if i % 4 == 2 else 0), at, step * 0.7, 0.26)
                    for h in range(2):
                        play('strings', up[(i * 2 + h) % len(up)], at + h * step * 0.5, step * 0.4, 0.07, 0.4)
                elif c == 'pop':
                    if i % 8 in (0, 3, 4, 7):
                        play('bass', base + (7 if i % 8 == 7 else 0), at, step * 0.9, 0.26)
                    if i % 2 == 0:
                        play(cv, up[[0, 1, 2, 1][i // 2 % 4] % len(up)], at, step * 1.5, 0.10, 0.35)
                    if i % 8 in (2, 6):
                        for m in up:
                            play('pizz', m, at, step * 0.7, 0.05, -0.35)
                elif c == 'battle':
                    play(cv, base + (12 if i % 4 == 3 else 0), at, step * 0.75, 0.27)
                    if i % 8 in (0, 3, 6):
                        for m in up:
                            play('strings', m, at, step * 0.7, 0.06, 0.35)
                elif c == 'gallop':
                    play(cv, base, at, step * 0.45, 0.28)
                    play(cv, base + (12 if i % 2 else 0), at + step * 0.5, step * 0.4, 0.18)
                    if i % 8 in (0, 3, 6):
                        for m in up:
                            play('brass', m, at, step * 0.7, 0.05, 0.35)

        # たいこ
        pat = DRUMS.get(S['drums'])
        if pat:
            fill = (b % 8 == 7) and S['drums'] in ('rock', 'rock2', 'taiko')
            for i in range(beat):
                cell = ('s' if i % 2 else 'sm') if fill and i >= 4 else pat[i % 8]
                for k in cell:
                    if k in DNAME:
                        nm, v = DNAME[k]
                        put(hits[nm], t0 + i * step, v * (0.34 if S['drums'] != 'light' else 0.22), {'hat': 0.35, 'tom': -0.35, 'rim': 0.25}.get(nm, 0))
            if b % 8 == 0 and S['drums'] in ('rock', 'rock2', 'taiko', 'march'):
                put(hits['crash'], t0, 0.16, 0.2)
        elif S['drums'] == 'wave' and b % 2 == 0:
            put(hits['wave'], t0, 0.07, 0.4 if b % 4 else -0.4)

    # ひびき（まわりこむ エコー）と 音量
    e = S.get('echo', 0.14)
    wet_l, wet_r = np.zeros(total), np.zeros(total)
    for i, (d, g) in enumerate(((3 * step, 0.6), (4.5 * step, 0.42), (0.041, 0.5), (0.067, 0.42), (0.113, 0.34), (0.171, 0.26))):
        k = int(d * SR)
        a, b_ = (L, R) if i % 2 else (R, L)
        wet_l += np.roll(a, k) * g
        wet_r += np.roll(b_, k) * g
    L, R = L + e * wet_l, R + e * wet_r
    X = np.stack([L, R], 1)
    X -= X.mean(0)
    X *= 0.172 * S['gain'] / np.sqrt((X ** 2).mean())
    X = np.tanh(X * 1.15) / 1.15
    return np.clip(X, -0.97, 0.97)


def main(args):
    os.makedirs(OUT, exist_ok=True)
    for name in SONGS:
        path = OUT + name + '.ogg'
        if args and args[0] != 'all' and name not in args:
            continue
        if os.path.exists(path) and not args:
            continue
        X = render(name)
        raw = (X * 32767).astype('<i2').tobytes()
        subprocess.run(['ffmpeg', '-y', '-v', 'error', '-f', 's16le', '-ar', str(SR), '-ac', '2', '-i', '-',
                        '-c:a', 'libvorbis', '-q:a', '4', path], input=raw, check=True)
        print('%-16s %5.1fびょう' % (name, len(X) / SR))


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main(sys.argv[1:])

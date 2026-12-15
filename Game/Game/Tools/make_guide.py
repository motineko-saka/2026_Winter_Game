# -*- coding: utf-8 -*-
"""新しい 要素（タマゴ・なつき・進化・もちもの・とばり など）を おしえてくれる 人を おく

  python Tools/make_guide.py      （Game フォルダで 実行。なんど 実行しても おなじに なる）

  ・けんきゅうじょ：なんでも 聞ける「ものしりな じょしゅ」（えらんで 聞く）
  ・町の お店：その 町に かんけいの ある 話を 1つずつ
  ・あずかりや：さいしょの 1かいだけ 使いかたの 説明
"""
import os

EVENT = 'Data/CSVData/Event.csv'
STORY = 'Data/Story/'
NPC = 'Data/Image/Character/Npc/'
MARK = '# ---- おしえてくれる 人（Tools/make_guide.py） ----'

# 話の なかみ：1つの 文字列が 1ページ
TOPIC = {
    'egg': ['なかよしの 2ひきを あずかりやに あずけると、\\nタマゴが 見つかる ことが あるの。',
            'オスと メスで、にた なかまどうし なのが だいじよ。\\nカガミンなら だれとでも なかよく なれるわ。',
            'タマゴは てもちに いれて あるくと かえるの。\\n親の わざや 個体値を うけつぐことも あるのよ。',
            'あずかりやは カミシロタウンの みなみ、\\nまんなか あたりの 家に あるわ。'],
    'friend': ['モンスターは いっしょに いるほど なついて くれるの。',
               'てもちに いれて あるいたり、レベルが あがったり すると\\nなつき度が あがるわ。たおれると すこし さがっちゃう。',
               'マシュモフや シャドネコは、とっても なつくと\\nレベルが あがった ときに 進化するのよ。',
               'いまの なつきぐあいは「つよさを みる」で\\nQか Eを おすと わかるわ。'],
    'evolve': ['レベルの ほかにも、進化の しかたは いろいろ あるの。',
               'キラメクスや ハナサクには たいようのいし、\\nユメクイや ミラコンには つきのいしを つかってみて。',
               'ギアボルト・ユウレイン・カガミンは こうかんで 進化するわ。\\nトモノタウンの きたの 家の こうかんやさんに たのむと いいわよ。',
               'なついて 進化する 子も いるの。\\nなかなか 進化しない ときは、なかよく なって みてね。'],
    'shiny': ['ごくまれに、いろの ちがう モンスターが あらわれるの。\\nでてきた とき キラキラ ひかるから すぐ わかるわ。',
              '名前の よこに ★が つくのが いろちがいの しるしよ。\\nであえたら ぜったいに にがさないでね！',
              '♂と ♀は オスと メスの しるし。\\nどちらでもない モンスターも いるのよ。'],
    'repel': ['まよけのおふだを つかうと、しばらくの あいだ\\nよわい 野生の モンスターが よってこなく なるよ。',
              'てもちの せんとうの 子より レベルの ひくい 野生だけ なんだ。\\nだから、つよい 子を せんとうに しておくと いいよ。',
              '「もちもの」から えらんで つかってね。'],
    'orb': ['宝珠には じょうけんが あうと\\nとても つかまえやすく なる ものが あるの。',
            'どうくつなら よいやみの宝珠、\\nみずや こおりの モンスターには さんごの宝珠。',
            'たたかいが はじまって すぐなら あさつゆの宝珠、\\nながびいたら ときわの宝珠が おすすめよ。',
            'なげる まえに、宝珠の せつめいを よんで みてね。'],
    'hold': ['モンスターには どうぐを 1つ もたせられるんだ。\\n「モンスター」→「もちもの」で もたせて あげて。',
             'きのみは ピンチの ときに じぶんで 食べるぞ。\\n食べたら なくなるから、また もたせて やりな。',
             'とくいな タイプの わざを つよくする どうぐも ある。\\n「いちずな」と つく どうぐは つよいが、おなじ わざしか 出せなく なる。'],
    'wall': ['はがねのとばりは ぶつりわざ、\\nひかりのとばりは とくしゅわざの ダメージを はんぶんに するの。',
             '5ターン つづくし、モンスターを 交代しても のこるのよ。\\nでも「とばりやぶり」で こわされちゃうから 気を つけてね。',
             '「みがわり」は、じぶんの HPを すこし つかって\\nかわりに こうげきを うけて もらう わざ。',
             'そらや じめんに かくれて いる あいてには\\nわざが あたらないわ。つぎの ターンに そなえましょう。'],
    'trap': ['あいての 足もとに わなを しかける わざが あるんだ。\\nいばらのわな・どくのとげわな・とがったほうせき だな。',
             'つぎに でてくる モンスターが ダメージを うけるぞ。\\nたくさん モンスターを つれた あいてに よく きくんだ。',
             'じぶんが しかけられたら「つむじはらい」で ふきとばせる。\\nかぜタイプは ういているから、いばらや どくとげは へいきだ。'],
    'trainer': ['宮殿の 主や 四柱は てごわいぞ。\\n道具で 回復したり、ふりに なると 交代したり してくる。',
                'きずついた あいてが 回復する まえに いっきに きめるか、\\nわなを しかけて 交代を ためらわせるのも てだな。',
                '「いちげきひっさつ」は あたれば かならず たおせる。\\nだが じぶんより レベルの 高い あいてには きかん。'],
    'stone': ['お店で うっている たいようのいし。\\nキラメクスや ハナサクに つかうと すがたが かわるよ！',
              'この 町の みなみにしの 家には、\\nモンスターの なつきぐあいを みてくれる おねえさんが いるんだ。'],
    'trade': ['この 町の きた、まんなか あたりの 家に\\nたびの こうかんやさんが いるの。',
              'こうかんで 進化する モンスターを つれていくと、\\nいちど あずかって、すぐに かえして くれるのよ。',
              'なみのりを するなら しおさいの宝珠も もっていってね。\\nうみの モンスターが つかまえやすいわ。'],
}

# お店の 人：(イベントID, ステージID, 絵, 名前, 話)。場所は どの お店も (11, 7)
SHOP_TALK = [
    (9940, 9, 'lady.png', 'おねえさん', ['egg']),
    (9941, 70, 'boy.png', 'おとこのこ', ['repel']),
    (9942, 71, 'explorer.png', 'たんけんか', ['trap']),
    (9943, 72, 'kid.png', 'こども', ['stone']),
    (9944, 73, 'girl.png', 'おんなのこ', ['trade']),
    (9945, 74, 'oneesan.png', 'おねえさん', ['shiny']),
    (9946, 75, 'veteran.png', 'ベテラン', ['hold']),
    (9947, 76, 'dancer.png', 'おどりこ', ['wall']),
    (9948, 77, 'maid.png', 'メイド', ['orb']),
    (9949, 78, 'ace_m.png', 'エリートトレーナー', ['trainer']),
]
MARIA = {'egg': 'タマゴ……！　なんて ロマンチック ですの！', 'repel': 'おさんぽの おともに ぴったり ですわね。', 'trap': 'まあ、ちょっぴり いじわる ですわね……。',
         'stone': 'きらきらの いし……。\\nつかうのが もったいない ですわ。', 'trade': 'さっそく うかがって みますわ！', 'shiny': 'キラキラの こに いちど あってみたい ですわ～！',
         'hold': 'おくりものを えらぶ みたいで たのしい ですわね。', 'wall': 'エレガントな まもり ですわ！', 'orb': 'ぜんぶ あつめて かざりたい ですわ……。',
         'trainer': 'のぞむ ところ ですわ！　エレガントに かって みせます！'}

# けんきゅうじょの じょしゅ：えらんで 聞ける（1ページ 4つまで）
MENU = [[('タマゴ', 'egg'), ('なつき度', 'friend'), ('いろいろな 進化', 'evolve')],
        [('いろちがい・性別', 'shiny'), ('もちもの・きのみ', 'hold'), ('宝珠の えらびかた', 'orb')],
        [('とばり・みがわり', 'wall'), ('わなの わざ', 'trap'), ('まよけのおふだ', 'repel')]]


def pages(who, key):
    return ''.join('#%s\n%s\n' % (who, p) for p in TOPIC[key])


def write_text(path, text):
    with open(path, 'wb') as f:
        f.write(text.replace('\n', '\r\n').encode('cp932'))


def lab_script():
    who = 'ものしりな じょしゅ'
    t = '// けんきゅうじょ：なんでも おしえてくれる じょしゅ（Tools/make_guide.py）\n'
    t += '#%s\nわたしは はかせの じょしゅ。\\nモンスターの ことなら なんでも 聞いて くださいね！\n' % who
    for i, page in enumerate(MENU):
        t += '*menu%d\n#%s\nなにが しりたい ですか？（%d／%d）\n@choice' % (i, who, i + 1, len(MENU))
        for label, key in page:
            t += ' "%s" %s' % (label, key)
        t += ' "%s" %s\n' % (('ほかの こと', 'menu%d' % (i + 1)) if i + 1 < len(MENU) else ('もう だいじょうぶ', 'bye'))
    for i, page in enumerate(MENU):
        for _, key in page:
            t += '*%s\n%s@jump more\n' % (key, pages(who, key))
    t += '*more\n#%s\nほかにも ききますか？\n@choice "きく" menu0 "もう だいじょうぶ" bye\n' % who
    t += '*bye\n#%s\nまた いつでも どうぞ！\n*fin\n' % who
    return t


def main():
    lines = open(EVENT, 'rb').read().decode('cp932').replace('\r\n', '\n').split('\n')
    if MARK in lines:
        cut = lines.index(MARK)
        rest = lines[cut + 1:]
        nxt = next((i for i, l in enumerate(rest) if l.startswith('# ---- ')), len(rest))
        lines = lines[:cut] + rest[nxt:]
    while lines and lines[-1] == '':
        lines.pop()
    # あずかりや：さいしょは 説明（Tools/make_breed.py の 9920 に 条件を つける）
    for i, l in enumerate(lines):
        c = l.split(',')
        if c[0] == '9920':
            c[5] = 'guide_daycare'
            lines[i] = ','.join(c)
            daycare = c
    lines.append(MARK)
    write_text(STORY + 'guide_lab.txt', lab_script())
    lines.append('9930,7,8,6,ACTION,got_starter,%sguide_lab.txt,0,%steacher.png@3x4' % (STORY, NPC))
    who = 'あずかりやの おじいさん'
    write_text(STORY + 'guide_daycare.txt', '// あずかりや：さいしょの 説明（Tools/make_guide.py）\n@on guide_daycare\n'
               '#%s\nここは あずかりや じゃ。\\nモンスターを 2ひきまで あずかるぞい。\n'
               '#%s\nおまえさんが あるいた ぶんだけ、あずけた 子も そだつ。\\nひきとる ときに おだいを いただくがの。\n'
               '#%s\nそれに なかよしの 2ひきを あずけると……\\nふしぎな タマゴが 見つかる ことも あるんじゃ。\n'
               '#{player}\nまあ、タマゴ！　すてき ですわ！\n'
               '#%s\nもう いちど 話しかけて くれれば、あずかろう。\n' % (who, who, who, who))
    lines.append('9931,%s,%s,%s,ACTION,!guide_daycare,%sguide_daycare.txt,0,%s' % (daycare[1], daycare[2], daycare[3], STORY, daycare[8]))
    for eid, stage, image, who, keys in SHOP_TALK:
        path = STORY + 'guide_shop_%d.txt' % stage
        text = '// お店の 人：%s（Tools/make_guide.py）\n' % '・'.join(keys)
        for k in keys:
            text += pages(who, k)
        text += '#{player}\n%s\n' % MARIA[keys[0]]
        write_text(path, text)
        lines.append('%d,%d,11,7,ACTION,,%s,0,%s%s@3x4' % (eid, stage, path, NPC, image))
    with open(EVENT, 'wb') as f:
        f.write(('\r\n'.join(lines) + '\r\n').encode('cp932'))
    print('おしえてくれる 人', len(SHOP_TALK) + 2)


if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    main()

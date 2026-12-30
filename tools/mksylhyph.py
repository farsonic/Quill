#!/usr/bin/env python3
# mksylhyph.py - (arexx branch) makes Hyphen .dic pattern files (what core/hyph.c reads) for languages
# whose words break by syllables, from the syllable rules themselves rather than from TeX patterns:
# Quill's own work, GPL-2.0-only like the rest (hyph-utf8's Russian and Turkish patterns are LPPL).
#
#   Turkish: a syllable starts with the consonant before each vowel (kar-deş, a-ra-ba, sa-at): a break
#            before every consonant + vowel pair, and between two vowels.
#   Russian: a break before a consonant + vowel pair (ко-ро-ва, сос-на, паль-то), between two vowels
#            (по-эт, ма-ок), never before й, ь or ъ, and after one before a vowel (подъ-езд, not
#            по-дъезд); a single letter is never left on a line, nor a word's first consonants alone.
#
# Usage: python3 tools/mksylhyph.py tr dict/hyph_tr_TR.dic
#        python3 tools/mksylhyph.py ru dict/hyph_ru_RU.dic
import sys

lang, out = sys.argv[1], sys.argv[2]
if lang == 'tr':
    vowels = 'aeıioöuüâîû'
    consonants = 'bcçdfgğhjklmnprsştvyzqwx'
    signs = ''
elif lang == 'ru':
    vowels = 'аеёиоуыэюя'
    consonants = 'бвгджзклмнпрстфхцчшщ'
    signs = 'йьъ'
else:
    sys.exit('mksylhyph.py: tr or ru')
pats = set()
for c in consonants:
    for v in vowels:
        pats.add('1' + c + v)            # a break before consonant + vowel
for v in vowels:
    for w in vowels:
        pats.add(v + '1' + w)            # between two vowels
for s in signs:
    pats.add('2' + s)                    # never before й, ь, ъ
    for v in vowels:
        pats.add(s + '1' + v)            # after one, before a vowel (подъ-езд, вь-юга, ма-йор is май-ор: ай-о)
# a word's first syllable has a vowel: no break after the consonants it starts with (здрав-ствуй-те,
# not зд-равст-вуй-те; вью-га, not вь-ю-га; stres, not st-res)
for a in consonants:
    for b in consonants + signs:
        pats.add('.' + a + b + '2')
        if lang == 'ru':
            for c in consonants + signs:
                pats.add('.' + a + b + c + '2')
with open(out, 'w', encoding='utf-8') as f:
    f.write('UTF-8\nLEFTHYPHENMIN 2\nRIGHTHYPHENMIN 2\n')
    for p in sorted(pats): f.write(p + '\n')
names = {'tr': 'Turkish', 'ru': 'Russian'}
with open(out[:-4] + '.txt', 'w', encoding='utf-8') as f:
    f.write('%s - made by Quill\'s tools/mksylhyph.py from %s\'s syllable rules (see the script).\n'
            'Quill\'s own work, GPL-2.0-only like Quill. A dictionary of your own (hyph-utf8\'s LPPL patterns,\n'
            'or LibreOffice\'s) put in its place with the same name is used instead.\n' % (out.split('/')[-1], names[lang]))

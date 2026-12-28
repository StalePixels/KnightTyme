"""What each part of a picture is made of.

A picture has a list of parts: (x1, y1, x2, y2, set pixels, clear pixels[, light]), the first that
holds a pixel wins. (set pixels, clear pixels[, light]) is all of the picture. Light is 0 to 7.
A picture of a room that is not here has the materials of the colours that the original gives it.
"""
INKS = {0: 'grey', 1: 'blue', 2: 'red', 3: 'violet', 4: 'green', 5: 'cyan', 6: 'gold', 7: 'steel'}

LOOKS = {
    'thing/02': [(0, 0, 7, 16, 'steel', 'blue', 5.5), ('steel', 'blue', 5)],
    'thing/03': [('steel', 'blue', 4.5)],                               # flux source, lead armour
    'thing/04': [(0, 0, 16, 5, 'red', 'cream'), ('cream', 'violet', 5.5)],  # advert
    'thing/05': [(4, 4, 12, 12, 'cyan', 'cyan', 5), ('gold', 'cyan', 5)],   # mirror
    'thing/06': [(3, 3, 13, 13, 'blue', 'blue', 4.5), ('cream', 'blue', 6)],
    'thing/07': [(3, 3, 13, 13, 'skin', 'blue', 5), ('cream', 'blue', 6)],
    'thing/08': [(3, 3, 13, 13, 'gold', 'blue', 5.5), ('blue', 'blue', 5)],
    'thing/09': [('cream', 'wood', 5.5)],                               # scroll
    'thing/0a': [('red', 'wood', 4.5)],                                 # boots
    'thing/0b': [(0, 0, 16, 5, 'steel', 'grey', 5), (5, 6, 12, 13, 'cyan', 'blue', 5), ('grey', 'grey', 3.5)],
    'thing/0c': [(0, 0, 7, 16, 'red', 'red', 5), ('cream', 'blue', 6)],    # cards
    'thing/0d': [('gold', 'red', 5)],                                   # shield
    'thing/0e': [(4, 4, 12, 12, 'cyan', 'violet', 5.5), ('gold', 'violet', 5)],
    'thing/0f': [('red', 'grey', 4.5)],                                 # laser
    'thing/10': [('cyan', 'blue', 4.5)],                                # fish
    'thing/11': [('steel', 'violet', 5)],                               # bypass
    'thing/12': [('blue', 'gold', 5)],                                  # manual
    'thing/13': [(0, 0, 16, 5, 'grey', 'grey', 3.5), (0, 5, 16, 12, 'gold', 'red', 5), ('grey', 'grey', 3.5)],
    'thing/14': [(0, 0, 16, 5, 'red', 'red', 5), ('cream', 'blue', 5.5)],
    'thing/15': [(0, 0, 4, 16, 'steel', 'steel', 5), (12, 0, 16, 16, 'steel', 'steel', 5), ('wood', 'red', 5)],
    'thing/16': [('gold', 'wood', 5)],                                  # ankh
    'thing/17': [('steel', 'grey', 5)],                                 # tankard
    'thing/18': [(8, 0, 16, 6, 'gold', 'red', 6), ('grey', 'violet', 3)],  # bomb
    'thing/19': [(0, 0, 9, 9, 'steel', 'blue', 5.5), ('wood', 'wood', 4.5)],
    'thing/1a': [('gold', 'wood', 5)],                                  # trumpet
    'thing/1b': [(0, 0, 16, 9, 'violet', 'violet', 5), ('wood', 'wood', 5)],
    'thing/1c': [('red', 'grey', 5)],                                   # gadget X
    'thing/1d': [(0, 0, 16, 6, 'gold', 'red', 6), ('grey', 'grey', 4)],
    'thing/1e': [('leaf', 'green', 4.5)],                               # plastinote
    'thing/1f': [(3, 0, 13, 5, 'red', 'red', 5), ('cream', 'red', 6)],
    'thing/20': [('cyan', 'cyan', 5.5)],                                # broken glass
    'thing/21': [('gold', 'wood', 5)],                                  # parts of the sundial
    'thing/22': [('leaf', 'grey', 3.5)],                                # gas mask
    'thing/23': [('violet', 'blue', 4.5)],                              # cloak
    'thing/24': [(4, 4, 12, 12, 'leaf', 'green', 5.5), ('steel', 'grey', 4.5)],
    'thing/25': [('green', 'green', 5)],                                # bottle
    'thing/26': [(0, 5, 16, 11, 'gold', 'red', 5.5), ('cyan', 'blue', 5)],
    'thing/27': [('red', 'wood', 4.5)],                                 # heart
    'thing/5a': [('gold', 'wood', 5.5)],                                # sundial
    'thing/5b': [(0, 0, 16, 5, 'gold', 'wood', 5), ('wood', 'wood', 4.5)],
    'thing/5c': [(5, 4, 11, 12, 'gold', 'red', 5.5), ('wood', 'wood', 4)],
    'thing/5d': [(3, 4, 13, 12, 'red', 'blue', 5), ('cream', 'blue', 5.5)],
    'thing/5e': [(4, 0, 12, 5, 'cyan', 'blue', 6), ('gold', 'wood', 6)],

    # Sharon, the droids, the watchers with one eye, Murphy and others, Forbin, Romie
    'thing/45': [(0, 0, 16, 6, 'gold', 'wood', 5), (0, 6, 16, 13, 'skin', 'red', 5), (0, 13, 16, 24, 'pink', 'red', 4.5),
                 ('violet', 'violet', 5)],
    'thing/46': [(0, 0, 16, 18, 'cyan', 'blue', 5.5), (0, 18, 16, 25, 'steel', 'blue', 5), ('gold', 'grey', 4.5)],
    'thing/47': [(4, 3, 12, 10, 'cream', 'blue', 6.2), (0, 0, 16, 13, 'violet', 'violet', 5), ('green', 'green', 4.8)],
    'thing/48': [(0, 0, 16, 4, 'wood', 'wood', 4), (0, 4, 16, 11, 'skin', 'red', 5), (0, 11, 16, 22, 'cyan', 'blue', 4.5),
                 ('grey', 'blue', 4)],
    'thing/50': [(0, 0, 16, 10, 'steel', 'blue', 5), (0, 10, 16, 14, 'skin', 'red', 5), (0, 14, 16, 24, 'red', 'wood', 4.5),
                 ('stone', 'wood', 4)],
    'thing/51': [(0, 0, 16, 12, 'cream', 'wood', 5), (0, 12, 16, 23, 'gold', 'red', 5), ('wood', 'wood', 4.5)],

    # He moves 2 pixels to the right with each picture, and so do the parts.
    'knight/*': [(-9, -1, 99, 5, 'steel', 'blue', 5.6), (-9, 5, 99, 11, 'steel', 'grey', 5.4),
                 (-9, 11, 99, 14, 'steel', 'blue', 4.6), (-9, 14, 99, 21, 'cyan', 'blue', 4.4), (-9, 21, 99, 27, 'steel', 'blue', 4.6),
                 ('gold', 'wood', 4.6)],

    'face/1': [(17, 6, 31, 18, 'cream', 'blue', 6), (0, 0, 48, 20, 'violet', 'blue', 5), ('pink', 'blue', 4.8)],
    'face/2': [(0, 0, 48, 8, 'gold', 'blue', 6), (14, 6, 34, 28, 'cyan', 'violet', 5), (0, 0, 48, 34, 'red', 'blue', 5.4), ('gold', 'blue', 6)],
    'face/3': [(0, 0, 48, 12, 'cream', 'red', 5.4), (0, 12, 48, 26, 'red', 'red', 5), ('wood', 'red', 4.6)],
    'face/4': [(0, 0, 48, 12, 'gold', 'blue', 5), (15, 12, 33, 32, 'skin', 'red', 5.4), ('steel', 'blue', 4.8)],
    'face/5': [(0, 12, 48, 24, 'leaf', 'green', 5.4), ('green', 'blue', 5)],
    'face/6': [(17, 6, 31, 18, 'cream', 'blue', 6), (0, 0, 48, 20, 'leaf', 'blue', 5), ('green', 'blue', 4.6)],
    'face/7': [(0, 0, 48, 10, 'pink', 'violet', 5.4), (13, 10, 35, 28, 'skin', 'violet', 5), ('violet', 'violet', 4.8)],
    'face/8': [(0, 0, 48, 26, 'wood', 'blue', 5.4), ('leaf', 'blue', 5)],
    'face/9': [(0, 0, 48, 9, 'gold', 'blue', 5.4), (14, 14, 34, 32, 'skin', 'blue', 5), ('cyan', 'blue', 5)],

    'space/moon': [('stone', 'stone', 5)],
    'space/moons': [('cream', 'wood', 5)],
    'space/starbase': [('steel', 'blue', 5)],
    'space/station': [('gold', 'blue', 5)],

    'scenery/28': [(0, 0, 88, 3, 'steel', 'blue', 6), (32, 0, 56, 24, 'skin', 'wood', 5), (32, 24, 56, 32, 'green', 'green', 4.6),
                   (0, 0, 32, 32, 'steel', 'blue', 4.8), ('steel', 'blue', 4.8)],
    'scenery/29': [(0, 0, 48, 7, 'cyan', 'blue', 5.6), (8, 8, 40, 22, 'red', 'red', 4.8), ('gold', 'wood', 4.8)],
    'scenery/34': [(0, 0, 40, 40, 'green', 'green', 4.8), ('steel', 'blue', 5.2)],
    'scenery/42': [('leaf', 'green', 4.6)],
    'scenery/53': [(0, 0, 32, 26, 'gold', 'wood', 4.8), ('steel', 'blue', 5)],
    'scenery/3f': [(0, 0, 32, 3, 'steel', 'blue', 5), ('tint', 'blue', 4.8)],
    'scenery/4a': [('steel', 'blue', 4.6)],
}
for _n in ('2a', '2b', '2c', '2d', '2e', '2f', '30'):
    LOOKS['scenery/' + _n] = [('stone', 'wood', 4.4)]

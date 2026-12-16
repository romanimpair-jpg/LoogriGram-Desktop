import sys, os

# LoogriGram: Qt 6.12.1, as upstream pins for every platform since dropping
# Qt 5 on 19 Nov 2026 (38e42cc143; qt_version.py set by 86fad5e748). It was
# Qt 5.15.19 unless "qt6" was passed: the media viewer's white flash came
# from Qt 6's RHI renderer (LOOGRIGRAM.md, "Qt 5, not Qt 6"), and the move
# back is the user's attempt to keep Qt 6 without it (2026-12-16).
def resolve(arch):
    os.environ['QT'] = '6.12.1'
    return True

"""Build a stock RM2k/2k3 map and indexed pictures. No runtime scripts required.
Usage: python tools/netplay_party_sample.py <new empty output directory> [--v2 lock|roll]

By default the map remains byte-identical to the legacy four-seat sample.
For V2 use a lock or roll ticket for room 438, rules 1. Reserve V1..V34.
"""
from contextlib import contextmanager
from pathlib import Path
import struct
import argparse
import zlib


def number(v):
    # LCF stores integer groups most significant first.
    v &= 0xffffffff
    b = bytes([v & 127])
    while v > 127:
        v >>= 7
        b = bytes([128 | (v & 127)]) + b
    return b


def field(k, data):
    if isinstance(data, int):
        data = number(data)
    return number(k) + number(len(data)) + data


def one(data):
    return b'\x01\x01' + data + b'\x00'


commands = []
depth = 0


def emit(code, *params, text=''):
    commands.append((code, depth, text, params))


def netplay(line):
    text = '@netplay ' + line
    assert len(text) <= 40
    emit(12410, text=text)


def var(i, value, op=0, ref=False):
    emit(10220, 0, i, i, op, int(ref), value, 0)


@contextmanager
def when(i, value, comparison=0, ref=False):
    global depth
    emit(12010, 1, i, int(ref), value, comparison, 0)
    depth += 1
    yield
    emit(10)
    depth -= 1
    emit(22011)


def show(slot, name, x=160, y=120):
    emit(11110, slot, 0, x, y, 0, 100, 0, 1, 100, 100, 100, 100, 0, 0, text='Party' + name)


def move(slot, vx, vy):
    emit(11120, slot, 1, vx, vy, 0, 100, 0, 1, 100, 100, 100, 100, 0, 0, 0, 0)


def event(mode=None):
    commands.clear()

    def party(legacy, modern):
        if not mode:
            netplay('party ' + legacy)
        elif modern:
            netplay(modern)

    # V2 V5 holds the rule version and V20 is the waiting command status.
    # Sample phase once per lobby tick. A waiting command resumes at the
    # next instruction, so a successful start loads the board on the next tick.
    # V1 active, V2 stage, V3 phase, V4 room, V5 mode, V6 seats.
    # V7..V14 lobby and loop scratch, V15 frame, V16 winner.
    # V17 target, V18 center, V19 awarded, V21..24 X, V25..28 Y, V31..34 scores.
    var(1, 0)
    party('active 1', 'frame active > 1')
    with when(1, 0):
        with when(2, 0):
            var(7, 0)
            party('capabilities 7', f'sys has {mode} > 7')
            with when(7, 0):
                show(10, 'Offline')
                var(2, 9)
            with when(7, 1):
                var(4, 438)
                var(5, 1 if mode else 0)
                var(6, 4)
                var(8, 1)
                party('open 4 5 6 6', f'{mode} open 4 6 6 5 > 20')
                var(2, 1)
                show(10, 'Wait')
        party('phase 3', 'match phase > 3')
        if mode:
            with when(20, 0, 4):
                var(3, -1)
        with when(3, 2):
            party('count 7', 'match info > 9 7 11 10 12')
            party('self 9', None)
            for seat in range(1, 5):
                with when(9, seat):
                    show(11, 'P' + str(seat), 160, 164)
            with when(7, 6, 0, True):
                party('ready_at 9 10', 'match ready_at 9 > 10')
                with when(10, 0):
                    party('ready 8', 'match ready 8 > 20')
                party('host 11', None)
                with when(11, 1):
                    var(12, 0)
                    for seat in range(1, 5):
                        var(13, seat)
                        party('ready_at 13 14', 'match ready_at 13 > 14')
                        var(12, 14, 1, True)
                    with when(12, 6, 0, True):
                        party('launch', 'match start > 20')
        with when(3, 3):
            emit(11130, 10)
            emit(11130, 11)
            show(1, 'Board')
            var(16, 0)
            var(17, 160)
            var(18, 122)
            show(2, 'Lamp', 160, 122)
            for seat in range(1, 5):
                y = 58 + 42 * (seat - 1)
                var(20 + seat, 64)
                var(24 + seat, y)
                var(30 + seat, 0)
                show(2 + seat, 'P' + str(seat), 64, y)
                show(7 + seat, 'Score0', 303, y)
                with when(9, seat):
                    show(7, 'P' + str(seat), 172, 20)
            var(2, 2)
            party('begin', 'match loaded > 20')
        with when(3, 5):
            party('result 16', 'match result > 7 16 15')
            show(12, 'End')
            for seat in range(1, 5):
                with when(16, seat):
                    show(13, 'P' + str(seat), 160, 150)
            emit(11410, 10)
            party('close', 'match leave > 20')
            var(2, 9)
        with when(3, 0, 4):
            show(12, 'Error')
            party('close', 'match leave > 20')
            if mode:
                var(20, 0)
            var(2, 9)
    with when(1, 1):
        party('frame 15', 'frame index > 15')
        var(19, 0)
        for seat in range(1, 5):
            x = 20 + seat
            var(13, seat)
            party('left 13 14', 'frame left 13 > 14')
            with when(14, 1):
                var(x, 2, 2)
            party('right 13 14', 'frame right 13 > 14')
            with when(14, 1):
                var(x, 2, 1)
            with when(x, 44, 4):
                var(x, 44)
            with when(x, 284, 3):
                var(x, 284)
            move(2 + seat, x, 24 + seat)
            with when(19, 0):
                with when(x, 17, 0, True):
                    var(19, 1)
                    var(30 + seat, 1, 1)
                    for score in range(1, 4):
                        with when(30 + seat, score):
                            show(7 + seat, 'Score' + str(score), 303, 58 + 42 * (seat - 1))
                    with when(30 + seat, 3):
                        var(16, seat)
        with when(19, 1):
            # All players and viewers consume exactly one synchronized RNG draw.
            emit(10220, 0, 17, 17, 0, 3, 24, 140)
            var(17, 2, 3)
            move(2, 17, 18)
        with when(15, 1799, 1):
            party('stop 16', 'frame finish 16')
        with when(16, 0, 3):
            party('stop 16', 'frame finish 16')
    emit(10)
    assert depth == 0
    emit(0)  # LCF array terminator (4 zero bytes), distinct from END=10.
    data = b''.join(number(c) + number(d) + number(len(s)) + s.encode('ascii') +
                    number(len(a)) + b''.join(map(number, a)) for c, d, s, a in commands)
    page = field(2, b'\x00') + field(33, 4) + field(34, 0) + field(51, len(data)) + field(52, data)
    return field(1, b'Party') + field(2, 0) + field(3, 0) + field(5, one(page))


def lmu(mode=None):
    return (b'\x0aLcfMapUnit' + field(1, 1) + field(2, 20) + field(3, 15) +
            field(71, struct.pack('<H', 5000) * 300) + field(72, struct.pack('<H', 10000) * 300) +
            field(81, one(event(mode))) + field(91, 1) + b'\0')


colors = ['ff00ff', '111d2e', '21384d', 'f7f3da', 'ffc556', '50e3b1', '79befa', 'f78098', 'c1a6ff']
glyph = dict(zip('0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-<>',
    '75557 26227 71747 71717 55711 74717 74757 71111 75757 75717 '
    '25755 65656 34443 65556 74647 74644 34553 55755 72227 11152 55655 44447 57755 57775 25552 '
    '65644 25573 65655 34216 72222 55557 55552 55775 55255 55222 71247 00700 12421 42124'.split()))


def image(folder, name, w, h, fill=1, title='', sub=''):
    rows = [bytearray([fill]) * w for _ in range(h)]

    def rect(x, y, dx, dy, ink):
        for line in rows[y:y+dy]:
            line[x:x+dx] = bytes([ink]) * dx

    def text(s, x, y, z=2, ink=3):
        for char in s:
            for iy, bits in enumerate(glyph.get(char, '00000')):
                for ix in range(3):
                    if int(bits) & (4 >> ix):
                        rect(x+ix*z, y+iy*z, z, z, ink)
            x += 4*z

    if name == 'Lamp':
        rect(3, 0, 2, h, 4)
        for y in [16, 58, 100, 142]:
            rect(0, y-4, 8, 8, 4)
    elif name.startswith('Score'):
        text(name[-1], 3, 4, 2, 4)
    elif name.startswith('P'):
        seat = int(name[-1])
        rect(2, 2, 16, 16, seat+4)
        text(str(seat), 7, 5, 2, 1)
    elif name == 'Board':
        text('LIGHT RUN', 16, 14, 3)
        text('< MOVE >', 236, 17, 2, 4)
        for i in range(4):
            y = 58 + i * 42
            rect(14, y-15, 292, 31, 2)
            text(str(i+1), 20, y-5, 2, 5+i)
            rect(40, y, 251, 1, 1)
        text('FIRST TO 3', 120, 216, 2, 4)
    else:
        rect(0, 0, w, 4, 5)
        rect(0, h-4, w, 4, 5)
        text(title, w//2 - len(title)*6, 33, 3)
        text(sub, w//2 - len(sub)*4, 65, 2, 4)

    def chunk(t, data):
        return struct.pack('>I', len(data)) + t + data + struct.pack('>I', zlib.crc32(t+data))

    png = (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0)) +
           chunk(b'PLTE', bytes.fromhex(''.join(colors)).ljust(768, b'\0')) +
           chunk(b'IDAT', zlib.compress(b''.join(b'\0'+r for r in rows))) + chunk(b'IEND', b''))
    (folder / ('Party'+name+'.png')).write_bytes(png)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    parser.add_argument('--v2', choices=['lock', 'roll'])
    options = parser.parse_args()
    out = options.out
    out.mkdir(parents=True, exist_ok=False)
    pictures = out / 'Picture'
    pictures.mkdir()
    (out / 'Map0001.lmu').write_bytes(lmu(options.v2))
    image(pictures, 'Board', 320, 240)
    image(pictures, 'Lamp', 8, 160, 0)
    for i in range(1, 5):
        image(pictures, 'P'+str(i), 20, 20)
    for score in range(4):
        image(pictures, 'Score'+str(score), 12, 18, 1)
    image(pictures, 'Wait', 256, 128, title='LIGHT RUN', sub='WAITING FOR 4 PLAYERS')
    image(pictures, 'End', 256, 128, title='ROUND OVER', sub='WINNER OR DRAW')
    image(pictures, 'Error', 256, 128, title='DISCONNECTED', sub='RESTART TO TRY AGAIN')
    image(pictures, 'Offline', 256, 128, title='NETPLAY OFFLINE', sub='KAI PARTY REQUIRED')

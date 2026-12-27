"""Generate a stock RM2000/2003 map and indexed images for mode 2.
Usage: python tools/netplay_world_sample.py WorldDemo
"""
from pathlib import Path
import struct
import sys
import zlib

from netplay_party_sample import (
    commands, emit, field, glyph, image, move, number, one, party, show, var, when,
)


def values(first, *numbers):
    for i, n in enumerate(numbers, first):
        var(i, n)


def ask(command, label):
    # Returns to the wait, never to the operation. Submit at most once.
    party(command)
    emit(12110, label)
    emit(11410, 0)
    party('status 70')
    with when(70, 0):
        emit(12120, label)


def display(value, previous, first, x, y, count):
    # A separate digit image keeps this usable in unpatched editors.
    with when(value, previous, 5, True):
        var(previous, value, ref=True)
        var(67, value, ref=True)
        for pos in range(count - 1, -1, -1):
            var(68, 67, ref=True)
            var(68, 10, 5)
            for digit in range(10):
                with when(68, digit):
                    show(first + pos, 'Digit' + str(digit), x + 10 * pos, y)
            var(67, 10, 4)


def event():
    commands.clear()
    # Stage V10: 0 new, 1 connecting, 2 setup, 3 waiting for NPC, 4 playing,
    # 8 disconnected, 9 unsupported. V1..V76 follow the world tutorial.
    emit(11610, 60, 0, 1, 1, 1)
    var(62, 0)
    with when(60, 61, 5, True):
        var(62, 60, ref=True)
    var(61, 60, ref=True)
    with when(10, 8):
        with when(62, 5):
            var(10, 0)
            var(62, 0)
    with when(10, 0):
        emit(11960, 0)
        emit(11930, 0)
        show(1, 'Grove')
        values(1, 752, 2, 11, 0, 0, 0, 0)
        values(11, 1, 4, 2, 1, 5, 9)
        values(21, 20, 15, 3, 2)
        values(31, 1, 7, 46)
        values(41, 8, 2, 7)
        values(45, 2, 8, 1, 3, 0, 0)
        values(51, 2, 3, 1)
        values(71, -1, -1, -1, -1)
        party('capabilities 5')
        with when(5, 0):
            show(20, 'Unavailable')
            var(10, 9)
        with when(5, 1):
            var(5, 0)
            party('open 1 2')
            show(20, 'Connecting')
            var(10, 1)
    party('phase 4')
    with when(10, 1):
        with when(4, 2):
            party('world 5')
            party('persistent 6')
            party('host 7')
            with when(5, 0):
                party('close')
                show(20, 'Unavailable')
                var(10, 9)
            with when(5, 1):
                party('zone 3')
                show(20, 'Waiting')
                var(10, 2)
    with when(10, 2):
        # A returning player may be the new host but not the original signed
        # author. A denied configuration does not prevent playing an existing map.
        with when(7, 1):
            ask('arena 21..24', 1)
            ask('spawn 11..16', 2)
            ask('attr 31..33', 3)
            ask('timer 41..43', 4)
            ask('spawn 45..50', 5)
            ask('patrol 51..53', 6)
        var(10, 3)
    with when(10, 3):
        party('entity 11..16')
        with when(16, 0, 3):
            ask('hero 23 24', 7)
            with when(70, 1):
                emit(11130, 20)
                show(2, 'Ranger', 116, 138)
                show(4, 'Bird', 190, 92)
                with when(6, 1):
                    show(19, 'Saved', 273, 21)
                with when(6, 0):
                    show(19, 'Local', 273, 21)
                var(10, 4)
            with when(70, 0, 4):
                var(4, -1)
    with when(10, 4):
        party('wallet 27')
        party('clock 41..43')
        party('count 9')
        with when(9, 99, 3):
            var(9, 99)
        display(27, 71, 5, 26, 50, 6)
        display(42, 72, 11, 141, 50, 6)
        display(9, 73, 17, 266, 50, 2)
        party('entity 11..16')
        with when(15, 74, 5, True):
            var(74, 15, ref=True)
            with when(15, 0):
                show(3, 'Rest', 140, 138)
            with when(15, 0, 3):
                show(3, 'Slime', 140, 138)
        party('self 32')
        var(31, 0)
        var(31, 32, 2, True)
        party('entity 31..36')
        with when(36, 0, 3):
            # Draw a magnified strip of the map, columns 0..10.
            var(37, 32, ref=True)
            var(37, 24, 3)
            var(37, 44, 1)
            var(38, 138)
            move(2, 37, 38)
            for key, dx, bound, comparison in [(2, -1, 0, 3), (3, 1, 10, 4)]:
                with when(62, key):
                    with when(32, bound, comparison):
                        values(25, dx, 0)
                        ask('step 25 26', 8 + key)
            with when(62, 5):
                with when(15, 0, 3):
                    ask('hit 11', 12)
        # A different row contains a patrolling NPC. smooth gives pixels for
        # 16-pixel tiles. The right-hand marker is driven by the server clock.
        values(51, 2, 650)
        party('smooth 51..56')
        with when(56, 1):
            var(53, 56, 1)
            var(54, 92)
            move(4, 53, 54)
    with when(10, 1, 1):
        with when(10, 4, 2):
            with when(62, 6):
                var(4, -1)
            with when(4, 0, 4):
                party('close')
                show(20, 'Rejoin')
                var(10, 8)
    emit(11410, 0)
    emit(10)
    emit(0)
    data = b''.join(number(c) + number(d) + number(len(s)) + s.encode('ascii') +
                    number(len(a)) + b''.join(map(number, a)) for c, d, s, a in commands)
    page = field(2, b'\0') + field(33, 4) + field(34, 0) + field(51, len(data)) + field(52, data)
    return field(1, b'World') + field(2, 0) + field(3, 0) + field(5, one(page))


def lmu():
    return (b'\x0aLcfMapUnit' + field(1, 1) + field(2, 20) + field(3, 15) +
            field(71, struct.pack('<H', 5000) * 300) + field(72, struct.pack('<H', 10000) * 300) +
            field(81, one(event())) + field(91, 1) + b'\0')


def paint(folder, name, w, h):
    palette = ['ff00ff', '101c2a', '213956', 'f8efc9', 'ffbe55', '58dfbc',
               '84ccff', 'f77786', 'c3a8ef', '335272', '275649', '499761',
               '72c46b', '765653', '462e47', 'd48a53', '183847', 'fffaeb']
    pixels = [bytearray(w) for _ in range(h)]

    def rect(x, y, width, height, ink):
        assert x >= 0 and y >= 0 and x + width <= w and y + height <= h
        for row in pixels[y:y + height]:
            row[x:x + width] = bytes([ink]) * width

    def text(x, y, string, ink=3, scale=2):
        for c in string:
            for r, line in enumerate(glyph.get(c, '00000')):
                for col in range(3):
                    if (4 >> col) & int(line):
                        rect(x + col * scale, y + r * scale, scale, scale, ink)
            x += 4 * scale

    def sprite(rows):
        for y, row in enumerate(rows):
            for x, pix in enumerate(row):
                if pix != '.':
                    rect(2 * x, 2 * y, 2, 2, int(pix, 16))

    if name == 'Grove':
        rect(0, 0, 320, 240, 1)
        rect(0, 0, 320, 29, 2)
        rect(10, 9, 9, 9, 5)
        rect(13, 6, 3, 15, 5)
        text(25, 9, 'FIREFLY GROVE', 3)
        text(163, 10, 'WORLD 752', 6, 1)
        for x, caption, color in [(18, 'COINS', 4), (133, 'CLOCK', 6), (250, 'ONLINE', 5)]:
            text(x, 34, caption, color, 1)
        for x in (104, 218):
            rect(x, 34, 1, 21, 9)
        rect(0, 63, 320, 106, 2)
        rect(0, 103, 320, 66, 9)
        rect(0, 118, 320, 54, 16)
        for x in range(0, 320, 4):
            rect(x, 94 - (x * 19 % 23), 4, 38, 9)
            rect(x, 110 - (x * 13 % 13), 4, 27, 16)
        for x in range(0, 320, 32):
            height = 28 + ((x // 32) * 17) % 34
            rect(x + 14, 146 - height, 5, height, 14)
            for i in range(8):
                rect(x + 15 - 2*i, 130 - height + i*4, 2 + 4*i, 6, 10)
            for i in range(5):
                rect(x + 15 - 2*i, 130 - height + i*4, 2 + 4*i, 3, 11)
        for i in range(28):
            rect((43*i + 7) % 318, 66 + 11*i % 61, 2, 2, 4 if i % 3 else 5)
        rect(0, 147, 320, 5, 12)
        rect(0, 152, 320, 5, 11)
        rect(0, 157, 320, 11, 13)
        rect(0, 168, 320, 12, 14)
        for x in range(1, 312, 8):
            rect(x, 157, 3, 3 + x % 4, 11)
            rect(x + 3, 164, 3, 2, 15)
            rect(x, 168, 4, 5, 13)
        text(10, 192, '< > MOVE', 5)
        text(101, 192, 'OK HIT', 4)
        text(177, 192, 'CANCEL LEAVE', 6)
        text(10, 215, 'HIT FROM ONE STEP AWAY', 3, 1)
        text(186, 215, 'RESPAWN 5 SEC', 8, 1)
    elif name == 'Ranger':
        sprite(['...555....', '..55cc5...', '.55cccc5..', '5ccccc55..', '.1ffff11..',
                '..33e33...', '..33e33...', '.555555.4.', '.3555ab44.', '..e11e.4..', '..e..e....'])
    elif name == 'Slime':
        sprite(['....77....', '...7787...', '..777777..', '.77377777.', '.71e771e7.',
                '77ee77ee77', '7777777777', '8777777778', '.8eeeeee8.'])
    elif name == 'Rest':
        sprite(['..........', '..........', '.....4....', '....434...', '.....4....',
                '..........', '..........', '..999999..', '.11111111.'])
    elif name == 'Bird':
        sprite(['6......6..', '666.4.666.', '.6664466..', '..65555344', '...55551..', '....11....'])
    elif name.startswith('Digit'):
        text(1, 1, name[-1], 3)
    else:
        label = 'SAVED' if name == 'Saved' else 'TEMP'
        text(4, 1, label, 5 if name == 'Saved' else 4)

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))

    data = b''.join(b'\0' + row for row in pixels)
    result = (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0)) +
              chunk(b'PLTE', bytes.fromhex(''.join(palette)).ljust(768, b'\0')) +
              chunk(b'IDAT', zlib.compress(data)) + chunk(b'IEND', b''))
    (folder / ('Party' + name + '.png')).write_bytes(result)


if __name__ == '__main__':
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=False)
    pics = out / 'Picture'
    pics.mkdir()
    (out / 'Map0001.lmu').write_bytes(lmu())
    for spec in [('Grove', 320, 240), ('Ranger', 20, 22), ('Slime', 20, 18),
                 ('Rest', 20, 18), ('Bird', 20, 12), ('Saved', 48, 12), ('Local', 48, 12)]:
        paint(pics, *spec)
    for digit in range(10):
        paint(pics, 'Digit' + str(digit), 8, 12)
    for msg in [('Unavailable', 'OFFLINE', 'USE KAI WEB WITH WORLD SUPPORT'),
                ('Connecting', 'CONNECTING', 'CANCEL TO LEAVE'),
                ('Waiting', 'WAIT FOR OWNER', 'CANCEL TO LEAVE'),
                ('Rejoin', 'LEFT THE GROVE', 'PRESS OK TO JOIN')]:
        image(pics, msg[0], 256, 112, title=msg[1], sub=msg[2])
    (out / 'README.txt').write_text(
        '萤火林  WorldDemo\n\n在 RPG Maker 2000 或 2003 新建空白工程，地图 1 设为 20×15，使用第一个图块组。'
        '放好主角初始位置，至少预留 76 个变量与 20 张图片。保存关闭后，将本目录中的 Map0001.lmu 及 Picture 复制到工程根目录。'
        '只在新工程上操作，不要覆盖自己的作品。事件位于左上角 (0,0)，可直接双击编辑。\n\n'
        '使用支持世界指令的 Kai Web 和配套中继。测试房号 752、模式 2、分区 11、规则版本 1。'
        '独立服务先让 KAI_PARTY_OWNER 指定的作者持 752 号房、规则版本 1 的 build 票据进入，再让其他玩家持同房同版本的 play 票据进来。WAIT FOR OWNER 表示在等作者创建怪物。'
        '原版编辑器只用于制作，旧播放器会显示 OFFLINE。\n\n'
        '按确定键攻击身旁的红色怪物，左右键每按一次移动一格。站在怪物左边或右边紧邻的一格攻击。'
        '即使两个人同时按，也只有一方获得 9 点奖励。五秒后怪物复活。取消键离开，确定键重新进入。\n'
        'COINS 是自己的累计奖励，CLOCK 每两秒增加 7，ONLINE 是当前人数（最多显示 99）。'
        '画面仅画本人的主角。蓝鸟在另一排自动巡逻。SAVED 表示独立服务，空房后休眠，再次进入时补算计时、复活和巡逻。用同一账号读回奖励。'
        'TEMP 表示临时房，空房后重新开始。\n', encoding='utf-8-sig')

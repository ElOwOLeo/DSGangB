import argparse, ctypes, random, select, socket, struct, sys, time

MAGIC, PORT, WINDOW = 0x4C444752, 7777, 24
JOIN, START, INPUT = 1, 2, 3
HEADER = struct.Struct('<IBBH')
JOIN_PACKET = struct.Struct('<IBBHBBB11s')
START_PACKET = struct.Struct('<IBBHIBBBBBhhh6B11s11sB')
INPUT_PACKET = struct.Struct('<IBBHIHHII24H')
FRAME = 1 / 60
KEYMAP = {0x27: 1, 0x25: 2, 0x26: 4, 0x28: 8, ord('Z'): 16, ord('X'): 32, ord('A'): 64,
          ord('S'): 128, 0x20: 256, ord('C'): 512, ord('V'): 1024, ord('B'): 2048}

parser = argparse.ArgumentParser()
parser.add_argument('host')
parser.add_argument('--keys', action='store_true')
parser.add_argument('--lead', type=int)
parser.add_argument('--ticks', type=int, default=10**9)
args = parser.parse_args()
if args.keys and sys.platform != 'win32':
    parser.error('--keys needs Windows')
lead = args.lead if args.lead is not None else (2 if args.keys else 8)

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setblocking(False)
room, stamp, peer_stamp, delay = 0, 0, 0, 6
random_keys, history, started, host_tick, newest = 0, {}, False, None, 0
received, worst_receive_gap, worst_send_gap = 0, 0.0, 0.0
last_receive = last_send = None
next_frame = report = time.perf_counter()


def read_keys():
    global random_keys
    if args.keys:
        state = ctypes.windll.user32.GetAsyncKeyState
        return sum(bit for code, bit in KEYMAP.items() if state(code) & 0x8000)
    if random.random() < 0.05:
        random_keys = random.choice([0, 1, 2, 4, 8, 64, 128, 256])
    return random_keys


print('keys: arrows, Z/X grab, A/S punch, space jump, C lift, V dance, B flop' if args.keys else 'random inputs')
try:
    while newest < args.ticks:
        wait = max(0.0, next_frame - time.perf_counter())
        if select.select([sock], [], [], wait)[0]:
            try:
                data = sock.recv(256)
            except OSError:
                continue
            if len(data) < HEADER.size:
                continue
            magic, kind, slot, packet_room = HEADER.unpack_from(data)
            if magic != MAGIC or slot != 0:
                continue
            if kind == START and len(data) == START_PACKET.size:
                fields = START_PACKET.unpack(data)
                if not started:
                    print('start stage=%d cpus=%d delay=%d' % (fields[5], fields[8], fields[-1]))
                room, delay, started = packet_room, fields[-1], True
            elif kind == INPUT and len(data) == INPUT_PACKET.size:
                fields = INPUT_PACKET.unpack(data)
                now = time.perf_counter()
                if last_receive is not None:
                    worst_receive_gap = max(worst_receive_gap, now - last_receive)
                last_receive, received = now, received + 1
                room, peer_stamp, started = packet_room, fields[5], True
                host_tick = fields[4] if host_tick is None else max(host_tick, fields[4])
            continue
        now = time.perf_counter()
        next_frame = max(next_frame + FRAME, now - FRAME)
        if not started:
            sock.sendto(JOIN_PACKET.pack(MAGIC, JOIN, 1, 0, 2, 1, 1, b'PC'), (args.host, PORT))
            continue
        if host_tick is not None:
            first = host_tick + max(0, min(lead, WINDOW - 1 - delay)) if host_tick else 0
            for tick in range(host_tick, first + WINDOW):
                if tick not in history:
                    history[tick] = read_keys() if tick >= delay else 0
            newest = first + WINDOW - 1
            for tick in [t for t in history if t < host_tick - 120]:
                del history[tick]
            stamp = stamp % 65535 + 1
            sock.sendto(INPUT_PACKET.pack(MAGIC, INPUT, 1, room, first, stamp, peer_stamp, 0, 0,
                                          *[history.get(t, 0) for t in range(first, first + WINDOW)]), (args.host, PORT))
            if last_send is not None:
                worst_send_gap = max(worst_send_gap, now - last_send)
            last_send = now
        if now - report >= 2:
            print('received %3d/2s  worst gap from DSi %4.0f ms  worst PC send gap %4.0f ms'
                  % (received, worst_receive_gap * 1000, worst_send_gap * 1000))
            received, worst_receive_gap, worst_send_gap, report = 0, 0.0, 0.0, now
except KeyboardInterrupt:
    pass

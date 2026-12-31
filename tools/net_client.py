import random, socket, struct, sys

MAGIC, PORT, WINDOW = 0x4C444752, 7777, 12
JOIN, START, INPUT = 1, 2, 3
HEADER = struct.Struct('<IBBH')
JOIN_PACKET = struct.Struct('<IBBHBBB11s')
START_PACKET = struct.Struct('<IBBHIBBBBBhhh6B11s11s')
INPUT_PACKET = struct.Struct('<IBBHIHHII12H')

host = sys.argv[1] if len(sys.argv) > 1 else '127.0.0.1'
limit = int(sys.argv[2]) if len(sys.argv) > 2 else 10**9
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.settimeout(0.1)
room, stamp, keys, history, started, answered = 0, 0, 0, {}, False, 0

try:
    while answered < limit:
        if not started:
            sock.sendto(JOIN_PACKET.pack(MAGIC, JOIN, 1, 0, 2, 1, 1, b'PC'), (host, PORT))
        try:
            data = sock.recv(128)
        except (socket.timeout, ConnectionError):
            continue
        if len(data) < HEADER.size:
            continue
        magic, kind, slot, packet_room = HEADER.unpack_from(data)
        if magic != MAGIC or slot != 0:
            continue
        if kind == START and len(data) == START_PACKET.size:
            if not started:
                fields = START_PACKET.unpack(data)
                print('start seed=%d stage=%d cpus=%d' % (fields[4], fields[5], fields[8]))
            room, started = packet_room, True
        elif kind == INPUT and len(data) == INPUT_PACKET.size:
            fields = INPUT_PACKET.unpack(data)
            room, tick, peer_stamp = packet_room, fields[4], fields[5]
            started, answered = True, answered + 1
            for t in range(tick, tick + WINDOW):
                if t not in history:
                    if random.random() < 0.05:
                        keys = random.choice([0, 1, 2, 4, 8, 64, 128, 256])
                    history[t] = keys if t >= 4 else 0
            stamp = stamp % 65535 + 1
            sock.sendto(INPUT_PACKET.pack(MAGIC, INPUT, 1, room, tick, stamp, peer_stamp, 0, 0,
                                          *[history[t] for t in range(tick, tick + WINDOW)]), (host, PORT))
except KeyboardInterrupt:
    pass
print('input packets answered:', answered)

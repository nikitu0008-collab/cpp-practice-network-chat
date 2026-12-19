import socket

BAD = [b"", b"hello\n", b"ITTOP|1|MSG|1206\n", b"ITTOP|1|MSG|1206|Bob|no newline"]

for data in BAD:
    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    udp.sendto(data, ("127.0.0.1", 49500))
    udp.close()

    tcp = socket.create_connection(("127.0.0.1", 49500), timeout=2)
    tcp.sendall(data)
    tcp.settimeout(3)
    try:
        print("answer:", tcp.recv(1024))
    except OSError:
        print("no answer")
    tcp.close()

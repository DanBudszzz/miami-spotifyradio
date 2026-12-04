#!/usr/bin/env python3
"""Sends PCM to the payload's cast port, so the console side can be tested without a phone.

    python3 tools/mock-sender.py 192.168.1.50                  # 10 s, 440 Hz, 48 kHz stereo
    python3 tools/mock-sender.py 192.168.1.50 --rate 44100     # exercises the resampler
    python3 tools/mock-sender.py 192.168.1.50 --wav song.wav   # a real file (8/16-bit PCM WAV)
    python3 tools/mock-sender.py 192.168.1.50 --framed         # the SPR1 header instead of raw PCM
    python3 tools/mock-sender.py 192.168.1.50 --seconds 0      # keep streaming until Ctrl+C

Control lines the console sends back (CMD:NEXT ...) are printed as they arrive.
"""
import argparse
import math
import socket
import struct
import sys
import threading
import time
import wave


def tone(rate, seconds, freq, mono, amplitude=0.25):
    total = int(rate * seconds)
    step = 2 * math.pi * freq / rate
    buf = bytearray()
    for i in range(total):
        v = int(math.sin(step * i) * 32767 * amplitude)
        buf += struct.pack("<h", v)
        if not mono:
            buf += struct.pack("<h", v)
    return bytes(buf), total


def from_wav(path):
    with wave.open(path, "rb") as w:
        channels, width, rate = w.getnchannels(), w.getsampwidth(), w.getframerate()
        data = w.readframes(w.getnframes())
    if width != 2:
        raise SystemExit("only 16-bit PCM WAV is supported")
    return data, channels, rate, w.getnframes()


def reader(sock, stop):
    sock.settimeout(0.5)
    while not stop.is_set():
        try:
            chunk = sock.recv(256)
        except socket.timeout:
            continue
        except OSError:
            break
        if not chunk:
            break
        for line in chunk.decode("utf-8", "replace").splitlines():
            if line.strip():
                print("  <-", line.strip())


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("host")
    ap.add_argument("--port", type=int, default=9100)
    ap.add_argument("--seconds", type=float, default=10)
    ap.add_argument("--freq", type=float, default=440)
    ap.add_argument("--rate", type=int, default=48000)
    ap.add_argument("--mono", action="store_true")
    ap.add_argument("--framed", action="store_true")
    ap.add_argument("--wav")
    args = ap.parse_args()

    if args.wav:
        pcm, channels, rate, frames = from_wav(args.wav)
        print(f"{args.wav}: {frames} frames, {rate} Hz, {channels} ch")
    else:
        pcm, frames = tone(args.rate, args.seconds, args.freq, args.mono)
        channels, rate = (1 if args.mono else 2), args.rate
        print(f"tone {args.freq} Hz: {frames} frames, {rate} Hz, {channels} ch")

    sock = socket.create_connection((args.host, args.port), timeout=5)
    sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    stop = threading.Event()
    threading.Thread(target=reader, args=(sock, stop), daemon=True).start()

    if args.framed:
        sock.sendall(struct.pack("<4sIIII", b"SPR1", 1, rate, channels, 0))
    chunk = 4096
    sent = 0
    t0 = time.time()
    try:
        while True:
            for i in range(0, len(pcm), chunk):
                sock.sendall(pcm[i:i + chunk])
                sent += len(pcm[i:i + chunk])
                # pace roughly to real time so the game's buffer behaves like a live stream
                target = t0 + sent / (rate * channels * 2)
                behind = target - time.time()
                if behind > 0.02:
                    time.sleep(0.005)
            if args.seconds:
                break
            t0 = time.time()
            sent = 0
    except KeyboardInterrupt:
        pass
    finally:
        stop.set()
        sock.close()
    print(f"sent {sent} bytes")


if __name__ == "__main__":
    sys.exit(main())

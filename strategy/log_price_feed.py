

import socket
import csv
from datetime import datetime

# Configuration
HOST = '127.0.0.1'
PORT = 9000
OUTPUT_FILE = 'price_data.csv'

def main():
    print(f"Connecting to market data feed at {HOST}:{PORT}...")
    try:
        with socket.create_connection((HOST, PORT)) as sock, open(OUTPUT_FILE, mode='w', newline='') as csvfile:
            writer = csv.writer(csvfile)
            writer.writerow(['symbol', 'price', 'timestamp'])  # Header

            print("Connected. Logging data to price_data.csv. Press Ctrl+C to stop.\n")

            while True:
                data = sock.recv(1024).decode('utf-8')
                lines = data.strip().split('\n')
                for line in lines:
                    try:
                        symbol, price, timestamp = line.strip().split(',')
                        writer.writerow([symbol, price, timestamp])
                        print(f"Logged: {symbol}, {price}, {timestamp}")
                    except ValueError:
                        print(f"Malformed line skipped: {line}")

    except ConnectionRefusedError:
        print("Could not connect to market data feed. Make sure it's running.")

if __name__ == '__main__':
    main()
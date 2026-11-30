"""SQLite high scores -palvelin. Käynnistä: python server.py"""

from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
from urllib.parse import urlsplit
import hmac
import json
import math
import sqlite3

API_KEY = Path("/home/sulari/.retroidea-key").read_text().strip()

BASE = Path(__file__).resolve().parent
DB = BASE / "leaderboard.db"


def connect():
    connection = sqlite3.connect(DB, timeout=10)
    connection.row_factory = sqlite3.Row
    return connection


def init_db():
    with connect() as db:
        db.execute("""
            CREATE TABLE IF NOT EXISTS scores (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                score REAL NOT NULL CHECK(score >= 0),
                created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
            )
        """)

        # Sensor readings (separate table, not affected by keep_top_10)
        db.execute("""
            CREATE TABLE IF NOT EXISTS readings (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                device TEXT NOT NULL,
                temp REAL NOT NULL,
                rssi INTEGER,
                created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
            )
        """)

        # Kun tulos lisätään Pythonista TAI DB Browserista,
        # jätetään tietokantaan vain 10 suurinta tulosta.
        db.execute("""
            CREATE TRIGGER IF NOT EXISTS keep_top_10
            AFTER INSERT ON scores
            BEGIN
                DELETE FROM scores
                WHERE id NOT IN (
                    SELECT id FROM scores
                    ORDER BY score DESC, id DESC
                    LIMIT 10
                );
            END
        """)

        # Siivoa myös mahdolliset vanhat ylimääräiset tulokset.
        db.execute("""
            DELETE FROM scores
            WHERE id NOT IN (
                SELECT id FROM scores
                ORDER BY score DESC, id DESC
                LIMIT 10
            )
        """)


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(BASE), **kwargs)

    def send_json(self, data, status=200):
        payload = json.dumps(data, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)

    def do_GET(self):
        path = urlsplit(self.path).path
        if path == "/api/scores":
            with connect() as db:
                rows = db.execute("""
                    SELECT id, name, score FROM scores
                    ORDER BY score DESC, id DESC
                    LIMIT 10
                """).fetchall()
            return self.send_json([dict(row) for row in rows])

        # Don't serve hidden files/folders (.git, .gitignore), the database, code, logs or backups.
        if any(part.startswith(".") for part in path.split("/")) or \
           path.endswith((".db", ".db-journal", ".db-wal", ".db-shm", ".py", ".bak", ".log")):
            return self.send_error(404)
        return super().do_GET()

        key = self.headers.get("X-API-Key", "")
        if not hmac.compare_digest(key.encode(), API_KEY.encode()):
            return self.send_json({"error": "Unauthorized"}, 401)
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 1 <= length <= 2048:
                return self.send_json({"error": "Invalid request size"}, 400)
            data = json.loads(self.rfile.read(length))
            device = data.get("device")
            temp = data.get("temp")
            rssi = data.get("rssi")
            if not isinstance(device, str) or not 1 <= len(device) <= 30:
                return self.send_json({"error": "Bad device"}, 400)
            if type(temp) not in (int, float) or not math.isfinite(temp):
                return self.send_json({"error": "Bad temp"}, 400)
            if rssi is not None and type(rssi) is not int:
                return self.send_json({"error": "Bad rssi"}, 400)
            with connect() as db:
                db.execute(
                    "INSERT INTO readings (device, temp, rssi) VALUES (?, ?, ?)",
                    (device, temp, rssi),
                )
            return self.send_json({"ok": True}, 201)
        except (ValueError, TypeError, json.JSONDecodeError, AttributeError):
            return self.send_json({"error": "Invalid request"}, 400)
        except sqlite3.Error:
            return self.send_json({"error": "Database error"}, 500)

    def do_POST(self):
        path = urlsplit(self.path).path
        if path == "/api/data":
            return self.post_data()
        if path != "/api/scores":
            return self.send_json({"error": "Not found"}, 404)

        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 1 <= length <= 2048:
                return self.send_json({"error": "Invalid request size"}, 400)

            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict):
                return self.send_json({"error": "Invalid JSON object"}, 400)

            name = data.get("name")
            score = data.get("score")
            if not isinstance(name, str) or not (1 <= len(name.strip()) <= 30):
                return self.send_json({"error": "Name must be 1-30 characters"}, 400)
            if type(score) not in (int, float) or not math.isfinite(score) or score < 0:
                return self.send_json({"error": "Score must be nonnegative"}, 400)

            with connect() as db:
                db.execute(
                    "INSERT INTO scores (name, score) VALUES (?, ?)",
                    (name.strip(), score),
                )
                # Trigger on jo poistanut huonoimman, jos rivejä oli yli 10.
                rows = db.execute("""
                    SELECT name, score FROM scores
                    ORDER BY score DESC, id DESC LIMIT 10
                """).fetchall()

            return self.send_json({"ok": True, "scores": [dict(r) for r in rows]}, 201)

        except (ValueError, TypeError, json.JSONDecodeError):
            return self.send_json({"error": "Invalid request"}, 400)
        except sqlite3.Error:
            return self.send_json({"error": "Database error"}, 500)


if __name__ == "__main__":
    init_db()
    print("Leaderboard: http://localhost:8000")
    ThreadingHTTPServer(("127.0.0.1", 8000), Handler).serve_forever()

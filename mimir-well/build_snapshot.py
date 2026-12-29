import datetime as dt
import json
import os
from pathlib import Path
from google.oauth2.credentials import Credentials
from googleapiclient.discovery import build

OUT_DIR = Path("snapshot")
OUT_DIR.mkdir(exist_ok=True)


def fetch_calendar_tasks(max_results: int = 20) -> list[dict]:
    creds = Credentials.from_authorized_user_file(
        os.environ["GOOGLE_CALENDAR_TOKEN_JSON"],
        scopes=["https://www.googleapis.com/auth/calendar.readonly"],
    )
    service = build("calendar", "v3", credentials=creds)
    now_iso = dt.datetime.now(dt.timezone.utc).isoformat()
    events = (
        service.events()
        .list(
            calendarId=os.environ.get("GOOGLE_CALENDAR_ID", "primary"),
            timeMin=now_iso,
            maxResults=max_results,
            singleEvents=True,
            orderBy="startTime",
        )
        .execute()
        .get("items", [])
    )

    tasks = []
    for ev in events:
        start_raw = ev.get("start", {}).get("dateTime") or ev.get("start", {}).get("date", "")
        window = start_raw[11:16] if "T" in start_raw else "All-day"
        tasks.append(
            {
                "id": ev["id"][:30],
                "title": (ev.get("summary") or "Event")[:62],
                "window": window,
                "notes": (ev.get("description") or "")[:126],
                "completed": False,
                "snooze_count": 0,
            }
        )
    return tasks


def main() -> None:
    tasks = fetch_calendar_tasks()
    (OUT_DIR / "tasks.json").write_text(
        json.dumps({"generated_at": dt.datetime.now().isoformat(), "tasks": tasks}, indent=2)
    )
    (OUT_DIR / "well.json").write_text(
        json.dumps({"generated_at": dt.datetime.now().isoformat(), "channels": {}}, indent=2)
    )
    print(f"Wrote {len(tasks)} calendar tasks; well left empty.")


if __name__ == "__main__":
    main()

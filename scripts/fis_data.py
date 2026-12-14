import re
import sys
import time
from collections import defaultdict
from pathlib import Path

import numpy as np
import pandas as pd
import requests
from bs4 import BeautifulSoup

HEADERS = {
    "User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36"
}

CACHE_PATH = Path("data/fis_raw_cache.csv")

FIS_POINTS = {
    1: 100, 2: 80, 3: 60, 4: 50, 5: 45, 6: 40, 7: 36, 8: 32, 9: 29, 10: 26,
    11: 24, 12: 22, 13: 20, 14: 18, 15: 16, 16: 15, 17: 14, 18: 13, 19: 12, 20: 11,
    21: 10, 22: 9, 23: 8, 24: 7, 25: 6, 26: 5, 27: 4, 28: 3, 29: 2, 30: 1,
}


def get_event_links(season_code: int) -> list[str]:
    url = (
        f"https://www.fis-ski.com/DB/general/calendar-results.html"
        f"?eventselection=&place=&sectorcode=JP&seasoncode={season_code}"
        f"&categorycode=WC&disciplinecode=&gendercode=M&racedate=&racecodex="
        f"&nationcode=&seasonmonth=X-{season_code}&saveselection=-1&seasonselection="
    )
    resp = requests.get(url, headers=HEADERS, timeout=20)
    resp.raise_for_status()
    soup = BeautifulSoup(resp.text, "html.parser")

    event_links = set()
    for a in soup.find_all("a", href=True):
        href = a["href"]
        if "event-details.html" in href and "eventid=" in href:
            if href.startswith("/"):
                href = "https://www.fis-ski.com" + href
            event_links.add(href)
    return sorted(event_links)


def get_individual_races(event_url: str) -> list[tuple[str, bool]]:
    resp = requests.get(event_url, headers=HEADERS, timeout=20)
    resp.raise_for_status()
    soup = BeautifulSoup(resp.text, "html.parser")

    race_texts = defaultdict(list)
    for a in soup.find_all("a", href=True):
        href = a["href"]
        if "results.html" in href and "raceid=" in href:
            if href.startswith("/"):
                href = "https://www.fis-ski.com" + href
            race_texts[href].append(a.get_text(" ", strip=True))

    races = []
    for href, parts in race_texts.items():
        text = " ".join(parts)
        if "Team" in text or "Qualification" in text or "Training" in text or "Trial" in text:
            continue
        if "WC" not in text:
            continue
        if not re.search(r"\bM\b", text):
            continue

        is_flying = ("Flying" in text) or ("FH" in text)
        races.append((href, is_flying))
    return races


def parse_race_results(race_url: str, is_flying: bool) -> list[dict]:
    resp = requests.get(race_url, headers=HEADERS, timeout=20)
    resp.raise_for_status()
    soup = BeautifulSoup(resp.text, "html.parser")

    results = []
    for row in soup.select("a.table-row"):
        strings = list(row.stripped_strings)
        if len(strings) < 6:
            continue

        rank_text = strings[0].replace("=", "")
        if not rank_text.isdigit():
            continue

        year_idx = None
        for idx in range(2, min(6, len(strings) - 1)):
            if strings[idx].isdigit() and len(strings[idx]) == 4 and (1970 <= int(strings[idx]) <= 2012):
                year_idx = idx
                break

        if year_idx is None:
            continue

        rank = int(rank_text)
        full_name = strings[year_idx - 1]
        country = strings[year_idx + 1]

        results.append({
            "full_name": full_name,
            "country": country,
            "rank": rank,
            "points": FIS_POINTS.get(rank, 0),
            "is_flying": is_flying,
        })
    return results


def fetch_season(season_code: int) -> pd.DataFrame:
    print(f"Pobieranie sezonu {season_code - 1}/{str(season_code)[-2:]}...")
    event_links = get_event_links(season_code)
    all_rows = []

    for ev_url in event_links:
        races = get_individual_races(ev_url)
        for race_url, is_flying in races:
            rows = parse_race_results(race_url, is_flying)
            for r in rows:
                r["season"] = season_code
            all_rows.extend(rows)
            time.sleep(0.25)

    print(f"  -> Zebrano {len(all_rows)} wynikow indywidualnych.")
    return pd.DataFrame(all_rows)


def load_or_fetch_data(refresh: bool = False) -> pd.DataFrame:
    if CACHE_PATH.exists() and not refresh:
        print(f"Wczytywanie danych z lokalnego cache: {CACHE_PATH}")
        df = pd.read_csv(CACHE_PATH)
        df["is_flying"] = df["is_flying"].astype(bool)
        return df

    df_25 = fetch_season(2025)
    df_26 = fetch_season(2026)
    df_27 = fetch_season(2027)
    df_all = pd.concat([df_25, df_26, df_27], ignore_index=True)

    if not df_all.empty:
        CACHE_PATH.parent.mkdir(parents=True, exist_ok=True)
        df_all.to_csv(CACHE_PATH, index=False)
        print(f"Zapisano surowe dane do cache: {CACHE_PATH}")

    return df_all


def split_name(full_name: str) -> tuple[str, str]:
    parts = full_name.split()
    last_parts = [p for p in parts if p.isupper()]
    first_parts = [p for p in parts if not p.isupper()]

    if not last_parts or not first_parts:
        return parts[0], " ".join(parts[1:]) if len(parts) > 1 else parts[0]

    last_name = " ".join(p.title() for p in last_parts)
    first_name = " ".join(first_parts)
    return first_name, last_name


def compute_athlete_params(df_hist: pd.DataFrame, df_curr: pd.DataFrame, top_n: int = 65):
    def agg_stats(df: pd.DataFrame):
        if df.empty:
            return {}

        max_starts = int(df.groupby("full_name").size().max())
        prior = max(2, round(0.17 * max_starts))

        stats = {}
        for name, grp in df.groupby("full_name"):
            avg_pts = grp["points"].sum() / (len(grp) + 5)
            rank_std = grp["rank"].std() if len(grp) > 2 else 12.0
            flying = grp[grp["is_flying"]]
            normal = grp[~grp["is_flying"]]
            fly_diff = 0.0
            if len(flying) >= 2 and len(normal) >= 2:
                fly_diff = (flying["points"].mean() - normal["points"].mean()) / 50.0
            stats[name] = {
                "country": grp["country"].iloc[-1],
                "avg_pts": avg_pts,
                "rank_std": rank_std if not np.isnan(rank_std) else 12.0,
                "fly_diff": np.clip(fly_diff, -0.025, 0.035),
                "starts": len(grp),
            }
        return stats

    s25 = agg_stats(df_hist[df_hist["season"] == 2025])
    s26 = agg_stats(df_hist[df_hist["season"] == 2026])
    s27 = agg_stats(df_curr)

    all_names = set(s25.keys()) | set(s26.keys()) | set(s27.keys())
    hist_records = []
    curr_records = []

    for name in all_names:
        st25 = s25.get(name)
        st26 = s26.get(name)
        st27 = s27.get(name)

        country = (st27 or st26 or st25)["country"]
        first_name, last_name = split_name(name)

        # Baza historyczna: 70% sezon 2025/26 + 30% sezon 2024/25
        pts25 = st25["avg_pts"] if st25 else 0.0
        pts26 = st26["avg_pts"] if st26 else pts25 * 0.7
        hist_avg_pts = 0.7 * pts26 + 0.3 * pts25

        std_vals = [x["rank_std"] for x in (st25, st26) if x]
        avg_std = np.mean(std_vals) if std_vals else 12.0
        consistency = float(np.clip(0.022 + (avg_std / 20.0) * 0.028, 0.024, 0.050))

        fly_vals = [x["fly_diff"] for x in (st25, st26) if x]
        flying_bonus = float(np.mean(fly_vals)) if fly_vals else 0.0

        hist_skill = float(np.clip(0.925 + (hist_avg_pts / 75.0) * 0.13, 0.925, 1.055))
        hist_style = float(np.clip(17.2 + (hist_skill - 0.925) * 12.0, 17.2, 19.1))

        if st25 or st26:
            hist_records.append({
                "first_name": first_name,
                "last_name": last_name,
                "nation": country,
                "base_skill": round(hist_skill, 4),
                "consistency": round(consistency, 4),
                "base_style": round(hist_style, 2),
                "flying_bonus": round(flying_bonus, 4),
                "sort_pts": hist_avg_pts,
            })

        # Zestaw aktualny: 30% historia + 70% obecny sezon 2026/27 (tylko aktywni)
        if st27:
            curr_avg_pts = 0.3 * hist_avg_pts + 0.7 * st27["avg_pts"]
            curr_skill = float(np.clip(0.925 + (curr_avg_pts / 75.0) * 0.13, 0.925, 1.055))
            curr_style = float(np.clip(17.2 + (curr_skill - 0.925) * 12.0, 17.2, 19.1))

            curr_records.append({
                "first_name": first_name,
                "last_name": last_name,
                "nation": country,
                "base_skill": round(curr_skill, 4),
                "consistency": round(consistency, 4),
                "base_style": round(curr_style, 2),
                "flying_bonus": round(flying_bonus, 4),
                "sort_pts": curr_avg_pts,
            })

    def save_top(records, filepath):
        df = pd.DataFrame(records).sort_values("sort_pts", ascending=False).head(top_n)
        df = df.drop(columns=["sort_pts"]).reset_index(drop=True)
        df.insert(0, "id", range(1, len(df) + 1))
        df.to_csv(filepath, index=False)
        print(f"Zapisano {len(df)} zawodnikow do {filepath}")

    save_top(hist_records, "data/athletes_historical.csv")
    save_top(curr_records, "data/athletes_current.csv")


if __name__ == "__main__":
    refresh = "--refresh" in sys.argv
    df_all = load_or_fetch_data(refresh=refresh)

    df_hist = df_all[df_all["season"].isin([2025, 2026])]
    df_27 = df_all[df_all["season"] == 2027]

    if df_hist.empty or df_27.empty:
        print("UWAGA: Nie udalo sie pobrac danych — mozliwa zmiana klas HTML na fis-ski.com.")
    else:
        compute_athlete_params(df_hist, df_27, top_n=65)
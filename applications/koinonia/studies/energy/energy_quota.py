"""Subscription capacity and no-work refusals for the climate book."""

import asyncio
from datetime import datetime, timedelta, timezone
import json
from pathlib import Path
from tempfile import TemporaryDirectory

import studypath  # noqa: E402,F401
from koinonia.dispatch.host import Cohort, save


def windows(response):
    """Read the Codex subscription's ordinary windows. Ignore credits and other products."""
    table = response.get("rateLimitsByLimitId") or {}
    quota = table.get("codex") or response.get("rateLimits")
    if not isinstance(quota, dict) or quota.get("limitId") not in (None, "codex"):
        raise ValueError("No Codex subscription windows were reported.")
    found = {}
    for key in ("primary", "secondary"):
        window = quota.get(key)
        if window is None:
            continue
        used, reset = window.get("usedPercent"), window.get("resetsAt")
        if type(used) not in (int, float) or not 0 <= used <= 100 or type(reset) is not int:
            raise ValueError("Incomplete subscription window.")
        found[key] = {"usedPercent": used, "resetsAt": datetime.fromtimestamp(reset, timezone.utc).isoformat()}
    if not found:
        raise ValueError("No dated subscription windows were reported.")
    return found


async def capacity():
    """Read the current first-party account limits without starting a thread or model turn."""
    with TemporaryDirectory(prefix="climate-subscription-") as temp:
        folder = Path(temp)
        (folder / "roster.json").write_text("[]", encoding="utf-8")
        client = Cohort(folder)
        reader = None
        try:
            async with asyncio.timeout(40):
                reader = await client.boot(subscription_only=True)
                account = await client.request("account/read", {"refreshToken": False})
                if (account.get("account") or {}).get("type") != "chatgpt":
                    raise ValueError("The climate book requires its first-party subscription.")
                return windows(await client.request("account/rateLimits/read", {}))
        finally:
            proc = getattr(client, "proc", None)
            if proc is not None and proc.returncode is None:
                proc.stdin.close()
                try:
                    await asyncio.wait_for(proc.wait(), timeout=5)
                except TimeoutError:
                    proc.kill()
                    await proc.wait()
            if reader is not None:
                await reader
            await client.io.close()
            client.events.close()


async def allowance(root, observation, *, instant=None, inspect=None):
    """After a real refusal, reserve only one eligible turn until a later submission succeeds."""
    latest = observation.get("lastSubscriptionRefusal")
    if not latest:
        return {"slots": 4}
    last = datetime.fromisoformat(latest)
    success = observation.get("lastSuccessfulSubmission")
    if success and datetime.fromisoformat(success) > last:
        return {"slots": 4}
    stamp = instant or datetime.now(timezone.utc)
    file = root / "subscription-capacity.json"
    prior = json.loads(file.read_bytes()) if file.is_file() else {}
    same = prior.get("lastRefusal") == latest
    count = prior.get("probes", 0) if same or not success or not prior.get("lastRefusal") or (
        datetime.fromisoformat(prior["lastRefusal"]) >= datetime.fromisoformat(success)) else 0
    delay = timedelta(minutes=min(360, 15 * 2 ** min(count, 5)))
    due = last + delay
    if same and prior.get("nextCheck"):
        due = max(due, datetime.fromisoformat(prior["nextCheck"]))
    if stamp < due:
        state = {**(prior if same else {}), "slots": 0, "lastRefusal": latest, "probes": count,
                 "nextCheck": due.isoformat()}
        if state != prior:
            save(file, state)
        return state
    state = {"slots": 0, "lastRefusal": latest, "probes": count, "checked": stamp.isoformat()}
    try:
        limits = await (inspect or capacity)()
        state["windows"] = limits
        exhausted = [datetime.fromisoformat(w["resetsAt"]) for w in limits.values() if w["usedPercent"] >= 100]
        if exhausted:
            next_read = min(stamp + timedelta(minutes=30), max(exhausted))
            due = max(stamp + timedelta(seconds=45), next_read)
        elif observation.get("providerPending"):
            due = stamp + timedelta(seconds=45)
        else:
            state.update(slots=1, probes=count + 1)
            due = stamp + delay
    except (OSError, ValueError, RuntimeError, TimeoutError, KeyError, TypeError) as exc:
        state["checkError"] = type(exc).__name__
        due = stamp + timedelta(minutes=15)
    state["nextCheck"] = due.isoformat()
    save(file, state)
    return state


if __name__ == "__main__":
    print(json.dumps(asyncio.run(capacity())))

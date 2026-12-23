"""A small tool-using agent that triages POS logs (standard library only).

The agent loops: a planner picks a tool, the agent runs it, and the result is
added to memory until the planner finishes. The default planner is rule based.
A planner backed by an LLM can be passed in with the same signature.
"""
import re
import sys
from collections import Counter
from pathlib import Path

LINE = re.compile(r"^(\S+ \S+) (\w+)\s+(\w+) (.*)$")

ADVICE = {
    "payment": "Check the network path to the payment host and confirm that reversals succeeded.",
    "printer": "Check paper, cable and print service.",
    "scanner": "Check the scanner cable and the item database.",
}


def parse(text):
    return [m.groups() for m in map(LINE.match, text.splitlines()) if m]


def count_errors(events, _):
    return dict(Counter(component for _, level, component, _ in events if level == "ERROR"))


def show_context(events, component):
    return [f"{t} {lvl} {msg}" for t, lvl, c, msg in events if c == component and lvl != "INFO"]


def advise(_, component):
    return ADVICE.get(component, "No known advice. Escalate to an engineer.")


TOOLS = {"count_errors": count_errors, "show_context": show_context, "advise": advise}


def rule_planner(memory):
    """Return (tool, argument), or None when finished."""
    if "count_errors" not in memory:
        return "count_errors", None
    errors = memory["count_errors"]
    if not errors:
        return None
    worst = max(errors, key=errors.get)
    for tool in ("show_context", "advise"):
        if tool not in memory:
            return tool, worst
    return None


def run(log_text, planner=rule_planner, max_steps=5):
    events, memory = parse(log_text), {}
    for _ in range(max_steps):
        step = planner(memory)
        if step is None:
            break
        name, argument = step
        if name not in TOOLS:  # never run anything outside the allow list
            raise ValueError(f"unknown tool: {name}")
        memory[name] = TOOLS[name](events, argument)
    return memory


def report(memory):
    errors = memory.get("count_errors")
    if not errors:
        return "No errors found."
    worst = max(errors, key=errors.get)
    lines = [f"Likely problem area: {worst} ({errors[worst]} errors)", "Evidence:"]
    lines += [f"  {line}" for line in memory.get("show_context", [])]
    lines.append(f"Next step: {memory.get('advise', 'n/a')}")
    return "\n".join(lines)


if __name__ == "__main__":
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent / "sample_logs/lane3.log"
    print(report(run(path.read_text(encoding="utf-8"))))

#!/usr/bin/env python3
import re
import sys
from pathlib import Path


TUPLE_RE = re.compile(r"\((\d+)\s*,\s*(\d+)\s*,\s*([ST])\)")


def parse_instance(path: Path):
    depot = None
    capacity = None
    vehicles = None
    section = None
    arcs = set()
    required_counts = {}
    required_demand = {}

    def add_arc(u, v, required, demand):
        arcs.add((u, v))
        if required:
            required_counts[(u, v)] = required_counts.get((u, v), 0) + 1
            if (u, v) not in required_demand:
                required_demand[(u, v)] = float(demand)

    for raw in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        line = raw.strip()
        if not line:
            continue

        if ":" in line:
            key, value = line.split(":", 1)
            key = key.strip()
            value = value.strip()
            section = None
            if key in ("Depot", "Depot Node"):
                depot = int(value)
            elif key == "Capacity":
                capacity = float(value)
            elif key == "#Vehicles":
                vehicles = int(value)
            continue

        if line.startswith("ReE"):
            section = "ReE"
            continue
        if line.startswith("EDGE"):
            section = "NrE"
            continue
        if line.startswith("ReA"):
            section = "ReA"
            continue
        if line.startswith("ARC"):
            section = "NrA"
            continue

        parts = line.split()
        if section == "ReE" and len(parts) >= 6:
            u, v, demand = int(parts[1]), int(parts[2]), float(parts[4])
            add_arc(u, v, True, demand)
            add_arc(v, u, False, 0.0)
        elif section == "NrE" and len(parts) >= 4:
            u, v = int(parts[1]), int(parts[2])
            add_arc(u, v, False, 0.0)
            add_arc(v, u, False, 0.0)
        elif section == "ReA" and len(parts) >= 6:
            u, v, demand = int(parts[1]), int(parts[2]), float(parts[4])
            add_arc(u, v, True, demand)
        elif section == "NrA" and len(parts) >= 4:
            u, v = int(parts[1]), int(parts[2])
            add_arc(u, v, False, 0.0)

    if depot is None or capacity is None:
        raise ValueError(f"Instance malformed: {path}")
    return depot, capacity, vehicles, arcs, required_counts, required_demand


def parse_result(path: Path):
    routes = []
    current = None
    for raw in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        line = raw.strip()
        if not line:
            if current:
                routes.append(current)
                current = None
            continue
        if line.startswith("#"):
            continue
        if line.startswith("vehicle "):
            if current:
                routes.append(current)
            current = {"header": line, "steps": []}
            continue

        steps = [(int(a), int(b), c) for a, b, c in TUPLE_RE.findall(line)]
        if steps:
            if current is None:
                current = {"header": "", "steps": []}
            current["steps"].extend(steps)

    if current:
        routes.append(current)
    return routes


def verify_one(instance_path: Path, result_path: Path):
    depot, capacity, vehicles, arcs, req_counts, req_demand = parse_instance(instance_path)
    routes = parse_result(result_path)
    errors = []

    if vehicles is not None and vehicles > 0 and len(routes) != vehicles:
        errors.append(f"expected {vehicles} routes, got {len(routes)}")

    served_counts = {}
    route_demands = []
    for idx, route in enumerate(routes, start=1):
        steps = route["steps"]
        if not steps:
            errors.append(f"vehicle {idx}: empty route")
            route_demands.append(0.0)
            continue
        if steps[0][0] != depot:
            errors.append(f"vehicle {idx}: does not start at depot")
        if steps[-1][1] != depot:
            errors.append(f"vehicle {idx}: does not end at depot")

        demand = 0.0
        prev_to = None
        for i, (u, v, tag) in enumerate(steps):
            if (u, v) not in arcs:
                errors.append(f"vehicle {idx}: traverses nonexistent arc ({u},{v})")
            if i > 0 and prev_to != u:
                errors.append(f"vehicle {idx}: non-contiguous walk at step {i+1}")
            prev_to = v

            if tag == "S":
                if (u, v) not in req_counts:
                    errors.append(f"vehicle {idx}: marks non-required arc as service ({u},{v})")
                served_counts[(u, v)] = served_counts.get((u, v), 0) + 1
                demand += req_demand.get((u, v), 0.0)

        route_demands.append(demand)
        if demand > capacity + 1e-9:
            errors.append(f"vehicle {idx}: capacity exceeded ({demand} > {capacity})")

    for pair, required_n in req_counts.items():
        served_n = served_counts.get(pair, 0)
        if served_n != required_n:
            errors.append(f"required arc {pair} served {served_n}x (expected {required_n}x)")

    return errors, route_demands


def main():
    root = Path(__file__).resolve().parents[1]
    instances_dir = root / "instances"
    results_dir = root / "results"

    instance_files = sorted(instances_dir.glob("lavras*.dat"))
    if not instance_files:
        print("No lavras instances found.")
        return 1

    any_fail = False
    for instance_path in instance_files:
        result_path = results_dir / instance_path.name
        if not result_path.exists():
            print(f"[FAIL] {instance_path.name}: missing result file")
            any_fail = True
            continue

        errors, route_demands = verify_one(instance_path, result_path)
        if errors:
            any_fail = True
            print(f"[FAIL] {instance_path.name}")
            for e in errors:
                print(f"  - {e}")
        else:
            demands_txt = ", ".join(f"{d:.0f}" if abs(d - round(d)) < 1e-9 else f"{d:.2f}" for d in route_demands)
            print(f"[OK]   {instance_path.name} | route_demands=[{demands_txt}]")

    return 1 if any_fail else 0


if __name__ == "__main__":
    sys.exit(main())

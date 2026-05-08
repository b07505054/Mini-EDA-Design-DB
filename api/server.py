from __future__ import annotations

import json
import subprocess
import time
import uuid
from pathlib import Path
from typing import Literal

from fastapi import FastAPI, HTTPException
from pydantic import BaseModel, Field


REPO_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_NETLIST = REPO_ROOT / "examples" / "sample_design.net"
DEFAULT_EXE = REPO_ROOT / "build" / "Release" / "mini_eda_design_db.exe"


ToolIntent = Literal[
    "connectivity",
    "validation",
    "timing",
    "spice_log",
    "retrieval",
    "graph_visualization",
    "database_summary",
]


class ToolRequest(BaseModel):
    intent: ToolIntent
    top_cell: str = "TOP"
    object_name: str = ""
    payload: str = ""
    netlist_path: str = Field(default=str(DEFAULT_NETLIST))


class TraceEvent(BaseModel):
    request_id: str
    stage: str
    tool_name: str
    status: str
    elapsed_ms: int
    message: str


class ApiToolResponse(BaseModel):
    request_id: str
    ok: bool
    tool_name: str
    summary: str
    sections: list[dict[str, list[str]]]
    trace: list[TraceEvent]


app = FastAPI(
    title="Mini EDA Design DB API",
    version="0.2.0",
    description="FastAPI wrapper for agent-style EDA tool routing demos.",
)


def _trace(request_id: str, stage: str, tool_name: str, start: float, status: str, message: str) -> TraceEvent:
    return TraceEvent(
        request_id=request_id,
        stage=stage,
        tool_name=tool_name,
        status=status,
        elapsed_ms=int((time.perf_counter() - start) * 1000),
        message=message,
    )


def _parse_demo_sections(stdout: str) -> list[dict[str, list[str]]]:
    return [{"name": "cli_output", "items": stdout.splitlines()}]


@app.get("/health")
def health() -> dict[str, str]:
    return {"status": "ok"}


@app.get("/schemas/tool")
def tool_schema() -> dict:
    return json.loads((REPO_ROOT / "schemas" / "tool_schema.json").read_text(encoding="utf-8"))


@app.post("/tools/run", response_model=ApiToolResponse)
def run_tool(request: ToolRequest) -> ApiToolResponse:
    request_id = str(uuid.uuid4())
    trace: list[TraceEvent] = []

    start = time.perf_counter()
    if not DEFAULT_EXE.exists():
        trace.append(_trace(request_id, "validation", "fastapi_adapter", start, "error", "C++ demo executable not found."))
        raise HTTPException(status_code=503, detail="Build the C++ project before using the API: cmake --build build --config Release")
    trace.append(_trace(request_id, "validation", "fastapi_adapter", start, "ok", "Executable located."))

    start = time.perf_counter()
    netlist_path = Path(request.netlist_path)
    if not netlist_path.is_absolute():
        netlist_path = REPO_ROOT / netlist_path
    if not netlist_path.exists():
        trace.append(_trace(request_id, "input", "fastapi_adapter", start, "error", "Netlist file not found."))
        raise HTTPException(status_code=404, detail=f"Netlist not found: {netlist_path}")
    trace.append(_trace(request_id, "input", "fastapi_adapter", start, "ok", f"Using netlist {netlist_path}."))

    start = time.perf_counter()
    completed = subprocess.run(
        [str(DEFAULT_EXE), str(netlist_path)],
        cwd=str(REPO_ROOT),
        text=True,
        capture_output=True,
        check=False,
    )

    status = "ok" if completed.returncode == 0 else "error"
    message = "C++ router demo executed." if completed.returncode == 0 else completed.stderr
    trace.append(_trace(request_id, "tool_execution", request.intent, start, status, message))

    return ApiToolResponse(
        request_id=request_id,
        ok=completed.returncode == 0,
        tool_name=request.intent,
        summary="Executed Mini EDA C++ tool demo through FastAPI adapter.",
        sections=_parse_demo_sections(completed.stdout),
        trace=trace,
    )

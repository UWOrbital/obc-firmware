"""Exercise the production Python ctypes declarations against the C codec."""

import ast
import ctypes as c
from enum import IntEnum
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
interfaces = root / "interfaces"
source = interfaces / "obc_gs_interface/commands/python/__init__.py"
selected = {
    "AlertID",
    "AlertStatus",
    "TelemetryAlert",
    "_TelemU",
    "TelemetryData",
    "TelemId",
}
namespace = {name: getattr(c, name) for name in dir(c) if not name.startswith("_")}
namespace["IntEnum"] = IntEnum
module = ast.parse(source.read_text())
classes = ast.Module(
    body=[
        node
        for node in module.body
        if isinstance(node, ast.ClassDef) and node.name in selected
    ],
    type_ignores=[],
)
exec(compile(classes, str(source), "exec"), namespace)
Data = namespace["TelemetryData"]
with tempfile.TemporaryDirectory() as directory:
    library = Path(directory) / "codec.so"
    subprocess.run(
        [
            "cc",
            "-shared",
            "-fPIC",
            "-o",
            str(library),
            *[
                str(interfaces / path)
                for path in [
                    "obc_gs_interface/telemetry/obc_gs_telemetry_pack.c",
                    "obc_gs_interface/telemetry/obc_gs_telemetry_unpack.c",
                    "data_pack_unpack/data_pack_utils.c",
                    "data_pack_unpack/data_unpack_utils.c",
                ]
            ],
            *[
                "-I" + str(interfaces / path)
                for path in [
                    "obc_gs_interface/telemetry",
                    "obc_gs_interface/common",
                    "data_pack_unpack",
                ]
            ],
        ],
        check=True,
    )
    lib = c.CDLL(str(library))
    lib.packTelemetry.argtypes = [
        c.POINTER(Data),
        c.POINTER(c.c_uint8),
        c.c_size_t,
        c.POINTER(c.c_uint32),
    ]
    lib.unpackTelemetry.argtypes = [
        c.POINTER(c.c_uint8),
        c.POINTER(c.c_uint32),
        c.POINTER(Data),
    ]
    for state in (0, 1):
        entry = Data()
        entry.id = namespace["TelemId"].TELEM_ALERT
        entry.timestamp = 1234
        entry.alert.alert_id = namespace["AlertID"].LoadSwitchActivatedAlert
        entry.alert.status = state
        entry.alert.data_len = 3
        entry.alert.data[:3] = (0, 128, 255)
        buf = (c.c_uint8 * c.sizeof(Data))()
        written = c.c_uint32()
        assert lib.packTelemetry(c.byref(entry), buf, len(buf), c.byref(written)) == 0
        decoded = Data()
        offset = c.c_uint32()
        assert lib.unpackTelemetry(buf, c.byref(offset), c.byref(decoded)) == 0
        assert decoded.id == entry.id and decoded.timestamp == 1234
        assert (
            decoded.alert.alert_id == entry.alert.alert_id
            and decoded.alert.status == state
        )
        assert decoded.alert.data_len == 3 and list(decoded.alert.data[:3]) == [
            0,
            128,
            255,
        ]
        assert offset.value == written.value == 24
print("Python ctypes/C alert round trips passed")

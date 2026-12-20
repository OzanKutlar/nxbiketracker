"""Cross-platform test, build, packaging, and FTP deploy runner for nxbiketracker."""

import argparse
import ftplib
import hashlib
import io
import ipaddress
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parent
CONFIG_PATH = ROOT / ".nxbiketracker_switch.json"
LOCAL_NRO = ROOT / "nxbiketracker.nro"
REMOTE_DIR = "/switch/nxbiketracker"
REMOTE_NAME = "nxbiketracker.nro"
DEFAULT_FTP_PORT = 5000
FTP_TIMEOUT = 10
MAX_IP_ATTEMPTS = 5


def msys_to_windows_path(raw):
    """Convert MSYS2 paths like /opt/devkitpro or /c/devkitPro to Windows paths."""
    text = raw.strip().replace("\\", "/")
    if not text:
        return []
    results = []
    if len(text) >= 3 and text[0] == "/" and text[1].isalpha() and text[2] == "/":
        results.append(Path(f"{text[1].upper()}:{text[2:]}"))
    if text.lower().startswith("/opt/devkitpro"):
        suffix = text[len("/opt/devkitpro"):].lstrip("/")
        for drive in "CDEFG":
            base = Path(f"{drive}:/devkitPro")
            results.append(base / suffix if suffix else base)
            msys_base = Path(f"{drive}:/msys64/opt/devkitpro")
            results.append(msys_base / suffix if suffix else msys_base)
    results.append(Path(raw))
    return results


def candidate_devkitpro_paths():
    env = os.environ.get("DEVKITPRO")
    candidates = []
    if env:
        if os.name == "nt":
            candidates.extend(msys_to_windows_path(env))
        else:
            candidates.append(Path(env))
    if os.name == "nt":
        for drive in "CDEFG":
            candidates.append(Path(f"{drive}:/devkitPro"))
            candidates.append(Path(f"{drive}:/msys64/opt/devkitpro"))
        local_app = os.environ.get("LOCALAPPDATA")
        if local_app:
            candidates.append(Path(local_app) / "devkitPro")
    else:
        candidates.extend([Path("/opt/devkitpro"), Path("/mnt/c/devkitPro")])
    return candidates


def find_devkitpro():
    for path in candidate_devkitpro_paths():
        try:
            if (path / "libnx/switch_rules").is_file():
                return path
        except OSError:
            continue
    return Path("C:/devkitPro") if os.name == "nt" else Path("/opt/devkitpro")


def to_msys_path(path):
    resolved = path.resolve()
    drive = resolved.drive.rstrip(":").lower()
    tail = resolved.as_posix().split(":", 1)[-1]
    return f"/{drive}{tail}"


def to_wsl_path(path):
    resolved = path.resolve()
    drive = resolved.drive.rstrip(":").lower()
    tail = resolved.as_posix().split(":", 1)[-1]
    return f"/mnt/{drive}{tail}"


def has_wsl():
    if os.name != "nt" or not shutil.which("wsl"):
        return False
    try:
        res = subprocess.run(["wsl", "sh", "-c", "command -v python3 >/dev/null 2>&1"],
                             capture_output=True, timeout=5)
        return res.returncode == 0
    except (OSError, subprocess.SubprocessError):
        return False


def wsl_has_devkitpro():
    if not has_wsl():
        return False
    try:
        res = subprocess.run(
            ["wsl", "sh", "-c",
             "test -f /opt/devkitpro/libnx/switch_rules || test -f /mnt/c/devkitPro/libnx/switch_rules"],
            capture_output=True, timeout=5,
        )
        return res.returncode == 0
    except (OSError, subprocess.SubprocessError):
        return False


def run_make(targets, devkitpro, jobs):
    extra = [f"-j{jobs}"] + list(targets)
    if os.name == "nt":
        bash = devkitpro / "msys2/usr/bin/bash.exe"
        if bash.is_file():
            dkp_posix = to_msys_path(devkitpro)
            root_posix = to_msys_path(ROOT)
            quoted = " ".join(shlex.quote(arg) for arg in extra)
            path_prefix = f"{dkp_posix}/tools/bin:{dkp_posix}/devkitA64/bin:/usr/bin"
            cmd = (
                f"cd {shlex.quote(root_posix)} && "
                f"export DEVKITPRO={shlex.quote(dkp_posix)} "
                f"DEVKITARM={shlex.quote(dkp_posix + '/devkitARM')} "
                f"DEVKITPPC={shlex.quote(dkp_posix + '/devkitPPC')} "
                f"PATH={shlex.quote(path_prefix)}:$PATH && "
                f"make {quoted}"
            )
            subprocess.run([str(bash), "-lc", cmd], cwd=ROOT, check=True)
            return
        if wsl_has_devkitpro():
            wsl_root = to_wsl_path(ROOT)
            quoted = " ".join(shlex.quote(arg) for arg in extra)
            cmd = (
                f"cd {shlex.quote(wsl_root)} && "
                "if [ -f /opt/devkitpro/libnx/switch_rules ]; then export DEVKITPRO=/opt/devkitpro; "
                "elif [ -f /mnt/c/devkitPro/libnx/switch_rules ]; then export DEVKITPRO=/mnt/c/devkitPro; fi && "
                f"make {quoted}"
            )
            subprocess.run(["wsl", "sh", "-c", cmd], cwd=ROOT, check=True)
            return
    env = os.environ.copy()
    env["DEVKITPRO"] = str(devkitpro)
    env.setdefault("PYTHON", sys.executable)
    subprocess.run(["make"] + extra, cwd=ROOT, env=env, check=True)


def run_python_only_tests():
    """Run unit tests that do not require a POSIX C compiler on native Windows."""
    loader = unittest.defaultTestLoader
    suite = unittest.TestSuite()
    module = __import__("tests.test_workout", fromlist=["BuildAndPackageTests"])
    suite.addTests(loader.loadTestsFromTestCase(module.BuildAndPackageTests))
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    if not result.wasSuccessful():
        raise RuntimeError("Python unit tests failed")


def find_host_cc():
    env_cc = os.environ.get("CC")
    if env_cc and shutil.which(env_cc):
        return env_cc
    for name in ("cc", "clang", "gcc"):
        if shutil.which(name):
            return name
    if os.name == "nt":
        dkp = find_devkitpro()
        for rel in ("msys2/usr/bin/gcc.exe", "msys2/mingw64/bin/gcc.exe", "msys2/ucrt64/bin/gcc.exe"):
            candidate = dkp / rel
            if candidate.is_file():
                return str(candidate)
    return None


def run_host_tests(sanitize=False):
    if sanitize:
        os.environ["NXBIKETRACKER_SANITIZE"] = "1"
    if os.name == "nt":
        if has_wsl():
            wsl_root = to_wsl_path(ROOT)
            env_prefix = "NXBIKETRACKER_SANITIZE=1 " if sanitize else ""
            res = subprocess.run(
                ["wsl", "sh", "-c",
                 f"cd {shlex.quote(wsl_root)} && command -v cc >/dev/null 2>&1 && "
                 f"{env_prefix}python3 -B -m unittest discover -s tests -v"],
                cwd=ROOT,
            )
            if res.returncode == 0:
                return
            raise RuntimeError("WSL unit test suite failed")
        host_cc = find_host_cc()
        if host_cc:
            os.environ.setdefault("CC", host_cc)
            suite = unittest.defaultTestLoader.discover(str(ROOT / "tests"))
            result = unittest.TextTestRunner(verbosity=2).run(suite)
            if not result.wasSuccessful():
                raise RuntimeError("Unit test suite failed")
            return
        print("build.py: running pure-Python unit tests on Windows (install WSL or gcc/clang for C harness tests).")
        run_python_only_tests()
        return
    host_cc = find_host_cc()
    if not host_cc:
        raise RuntimeError("Host C compiler ('cc'/'clang'/'gcc') not found; install clang or gcc to run host tests.")
    os.environ.setdefault("CC", host_cc)
    suite = unittest.defaultTestLoader.discover(str(ROOT / "tests"))
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    if not result.wasSuccessful():
        raise RuntimeError("Unit test suite failed")


class SwitchUnreachable(RuntimeError):
    """No FTP server answered at the given address."""


def validate_ip(text):
    if not isinstance(text, str):
        raise ValueError("Switch IP must be text")
    try:
        return str(ipaddress.IPv4Address(text.strip()))
    except ipaddress.AddressValueError as exc:
        raise ValueError(f"Invalid Switch IPv4 address: {text!r}") from exc


def validate_port(port):
    if isinstance(port, bool) or not isinstance(port, int) or not 1 <= port <= 65535:
        raise ValueError(f"Invalid FTP port: {port!r}")
    return port


def load_deploy_cache(path=CONFIG_PATH):
    """Return remembered IP, port, and optional last-uploaded digest metadata."""
    if not path.is_file():
        return {}
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
        out = {
            "ip": validate_ip(data["ip"]),
            "port": validate_port(data.get("port", DEFAULT_FTP_PORT)),
        }
        sha = data.get("sha256")
        size = data.get("size")
        if isinstance(sha, str) and len(sha) == 64 and isinstance(size, int) and size >= 0:
            out["sha256"] = sha
            out["size"] = size
        return out
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as exc:
        print(f"build.py: ignoring unreadable {path.name} ({exc})", file=sys.stderr)
        return {}


def load_switch_config(path=CONFIG_PATH):
    """Return the remembered {\"ip\", \"port\"}, or {} when missing or unreadable."""
    cached = load_deploy_cache(path)
    return {"ip": cached["ip"], "port": cached["port"]} if "ip" in cached else {}


def save_switch_config(ip, port, path=CONFIG_PATH, sha256=None, size=None):
    record = {"ip": validate_ip(ip), "port": validate_port(port)}
    if isinstance(sha256, str) and len(sha256) == 64 and isinstance(size, int) and size >= 0:
        record["sha256"] = sha256
        record["size"] = size
    payload = json.dumps(record, indent=2) + "\n"
    temp = path.with_name(path.name + ".tmp")
    temp.write_text(payload, encoding="utf-8")
    os.replace(temp, path)


def forget_switch_config(path=CONFIG_PATH):
    try:
        path.unlink()
    except FileNotFoundError:
        pass


def remember_switch(ip, port, path=CONFIG_PATH, sha256=None, size=None):
    try:
        save_switch_config(ip, port, path, sha256=sha256, size=size)
    except OSError as exc:
        print(f"build.py: deployed, but could not remember the Switch IP: {exc}", file=sys.stderr)


def prompt_ip(message, input_fn=input):
    """Ask for an IP; a blank answer or EOF means skip deployment."""
    try:
        return input_fn(message).strip()
    except EOFError:
        return ""


def ftp_connect(ip, port, factory=ftplib.FTP):
    ftp = factory()
    try:
        ftp.connect(ip, port, timeout=FTP_TIMEOUT)
        ftp.login()
    except ftplib.all_errors as exc:
        ftp.close()
        raise SwitchUnreachable(f"No FTP server answered at {ip}:{port} ({exc}). "
                                "Is the FTP server running on the Switch?") from exc
    ftp.set_pasv(True)
    return ftp


def ftp_ensure_dir(ftp, path):
    current = ""
    for part in [p for p in path.split("/") if p]:
        current += "/" + part
        try:
            ftp.mkd(current)
        except ftplib.error_perm:
            pass
    ftp.cwd(path)


def remote_size(ftp, name):
    try:
        ftp.voidcmd("TYPE I")
        return ftp.size(name)
    except ftplib.error_perm:
        return None


def remote_matches(ftp, name, data):
    if remote_size(ftp, name) != len(data):
        return False
    digest = hashlib.sha256()
    ftp.retrbinary(f"RETR {name}", digest.update)
    return digest.digest() == hashlib.sha256(data).digest()


def ftp_upload(ftp, name, data, existed=None):
    """Upload to .part and rotate existing file to .bak so a failed rename restores it."""
    part = name + ".part"
    bak = name + ".bak"
    ftp.storbinary(f"STOR {part}", io.BytesIO(data))
    if existed is None:
        existed = remote_size(ftp, name) is not None
    backed_up = False
    if existed:
        try:
            ftp.delete(bak)
        except ftplib.error_perm:
            pass
        try:
            ftp.rename(name, bak)
            backed_up = True
        except ftplib.error_perm:
            try:
                ftp.delete(name)
            except ftplib.error_perm:
                pass
    try:
        ftp.rename(part, name)
    except ftplib.all_errors:
        if backed_up:
            try:
                ftp.rename(bak, name)
            except ftplib.all_errors:
                pass
        raise
    if backed_up:
        try:
            ftp.delete(bak)
        except ftplib.error_perm:
            pass


def ftp_close(ftp):
    try:
        ftp.quit()
    except ftplib.all_errors:
        ftp.close()


def deploy(data, ip, port, factory=ftplib.FTP, cached_sha256=None, cached_size=None):
    """Upload data as /switch/nxbiketracker/nxbiketracker.nro and return a short status."""
    local_sha = hashlib.sha256(data).hexdigest()
    ftp = ftp_connect(ip, port, factory)
    try:
        ftp_ensure_dir(ftp, REMOTE_DIR)
        rsize = remote_size(ftp, REMOTE_NAME)
        existed = rsize is not None
        if existed and rsize == len(data):
            if cached_sha256 == local_sha and cached_size == len(data):
                return "Already up to date"
            if remote_matches(ftp, REMOTE_NAME, data):
                return "Already up to date"
        ftp_upload(ftp, REMOTE_NAME, data, existed=existed)
        return "Updated" if existed else "Uploaded (new)"
    except ftplib.all_errors as exc:
        raise RuntimeError(f"FTP deploy to {ip}:{port} failed: {exc}") from exc
    finally:
        ftp_close(ftp)


def initial_switch_ip(switch_ip, saved, interactive, input_fn):
    """First IP to try: \"\" means skip, None means nothing known and nobody to ask."""
    if switch_ip is not None:
        return switch_ip.strip()
    if "ip" in saved:
        return saved["ip"]
    if interactive:
        return prompt_ip("Switch IP for FTP deploy (blank to skip): ", input_fn)
    return None


def run_deploy(switch_ip, ftp_port, local=LOCAL_NRO, config_path=CONFIG_PATH,
               factory=ftplib.FTP, input_fn=input, interactive=None):
    """Push nxbiketracker.nro to the Switch over anonymous FTP, remembering a working IP."""
    if interactive is None:
        interactive = sys.stdin.isatty()
    if not local.is_file():
        raise RuntimeError(f"{local.name} not found; build it before deploying")
    data = local.read_bytes()
    local_sha = hashlib.sha256(data).hexdigest()
    saved = load_deploy_cache(config_path)
    port = validate_port(ftp_port if ftp_port is not None else saved.get("port", DEFAULT_FTP_PORT))
    candidate = initial_switch_ip(switch_ip, saved, interactive, input_fn)
    if candidate is None:
        print("build.py: no Switch IP remembered; skipping deploy (pass --switch-ip IP).")
        return None
    for _ in range(MAX_IP_ATTEMPTS):
        if not candidate:
            print("build.py: no Switch IP given; skipping deploy.")
            return None
        try:
            ip = validate_ip(candidate)
            use_cache = (ip == saved.get("ip") and port == saved.get("port"))
            status = deploy(
                data, ip, port, factory,
                cached_sha256=saved.get("sha256") if use_cache else None,
                cached_size=saved.get("size") if use_cache else None,
            )
        except (ValueError, SwitchUnreachable) as exc:
            if not interactive:
                raise RuntimeError(str(exc)) from exc
            print(f"build.py: {exc}", file=sys.stderr)
            candidate = prompt_ip("Switch IP (blank to skip deploy): ", input_fn)
            continue
        remember_switch(ip, port, config_path, sha256=local_sha, size=len(data))
        print(f"build.py: {status}: ftp://{ip}:{port}{REMOTE_DIR}/{REMOTE_NAME}")
        return status
    raise RuntimeError(f"No Switch answered after {MAX_IP_ATTEMPTS} attempts; deploy aborted")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clean", action="store_true", help="Clean build artifacts before building")
    parser.add_argument("--tests-only", action="store_true", help="Run host unit tests without building the Switch NRO")
    parser.add_argument("--sanitize", action="store_true", help="Compile and run host C tests with ASan and UBSan")
    parser.add_argument("--skip-tests", action="store_true", help="Skip host unit tests")
    parser.add_argument("--no-package", action="store_true", help="Build nxbiketracker.nro without creating the dist zip")
    parser.add_argument("-j", "--jobs", type=int, default=max(1, os.cpu_count() or 1),
                        help="Parallel make jobs")
    parser.add_argument("--switch-ip",
                        help="Switch IP for FTP deploy, remembered after a successful upload; pass \"\" to skip deploy")
    parser.add_argument("--ftp-port", type=int, default=None,
                        help=f"Switch FTP port (default: remembered port or {DEFAULT_FTP_PORT})")
    parser.add_argument("--deploy-only", action="store_true",
                        help="Upload the existing nxbiketracker.nro without running tests or building")
    parser.add_argument("--forget-switch", action="store_true", help="Delete the remembered Switch IP")
    args = parser.parse_args(argv)
    if args.ftp_port is not None and not 1 <= args.ftp_port <= 65535:
        parser.error("--ftp-port must be between 1 and 65535")
    devkitpro = find_devkitpro()
    try:
        if args.forget_switch:
            forget_switch_config()
            print("build.py: forgot the remembered Switch IP.")
        if args.deploy_only:
            run_deploy(args.switch_ip, args.ftp_port)
            return 0
        if args.clean:
            if (devkitpro / "libnx/switch_rules").is_file() or wsl_has_devkitpro():
                run_make(["clean"], devkitpro, args.jobs)
            else:
                for item in (ROOT / "build", ROOT / "dist", ROOT / "nxbiketracker.nro",
                             ROOT / "nxbiketracker.elf", ROOT / "nxbiketracker.nacp"):
                    if item.is_dir():
                        shutil.rmtree(item)
                    elif item.exists():
                        item.unlink()
        if not args.skip_tests:
            run_host_tests(sanitize=args.sanitize)
        if args.tests_only:
            return 0
        if not (devkitpro / "libnx/switch_rules").is_file() and not wsl_has_devkitpro():
            raise RuntimeError(
                f"Switch SDK (libnx) not found at {devkitpro} (checked C:/devkitPro and DEVKITPRO). "
                "Install devkitPro with switch-dev (devkitA64, libnx, switch-tools) or run with --tests-only."
            )
        if not (ROOT / "assets/icon.jpg").is_file():
            from tools import gen_icon
            icon_path = ROOT / "build/icon.jpg"
            gen_src = ROOT / "tools/gen_icon.py"
            if not icon_path.is_file() or icon_path.stat().st_mtime < gen_src.stat().st_mtime:
                gen_icon.generate_icon(icon_path)
        target = "all" if args.no_package else "package"
        run_make([target], devkitpro, args.jobs)
        run_deploy(args.switch_ip, args.ftp_port)
        return 0
    except (subprocess.CalledProcessError, RuntimeError, OSError) as exc:
        print(f"build.py: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())

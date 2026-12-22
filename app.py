#!/usr/bin/env python3
"""随心配 — 化学方程式配平器（图形前端）。

核心配平逻辑由 C++ 共享库实现，本文件通过 ctypes 调用它，
并用 tkinter 提供 Windows 下的图形界面。

运行开发版:
    python app.py
打包版 (PyInstaller, Windows):
    build\\suixinpei.exe
"""
import os
import sys
import ctypes

# tkinter is only needed for the GUI; keep the module importable (and the
# balance() ctypes layer usable) in headless environments such as CI.
try:
    import tkinter as tk
    from tkinter import ttk, messagebox
except Exception:  # noqa: BLE001 - any tkinter availability problem
    tk = ttk = messagebox = None

# ---------------------------------------------------------------------------
# Load the C++ shared library
# ---------------------------------------------------------------------------

_LIB_NAMES = {
    "win32": "chembalancer.dll",
    "darwin": "libchembalancer.dylib",
}


def _default_lib_name():
    if sys.platform in _LIB_NAMES:
        return _LIB_NAMES[sys.platform]
    return "libchembalancer.so"


def _candidate_dirs():
    exe_dir = os.path.dirname(sys.executable)
    dirs = [exe_dir]                                 # next to the .exe
    if getattr(sys, "frozen", False):
        dirs.append(os.path.join(exe_dir, "_internal"))  # PyInstaller onedir
        meipass = getattr(sys, "_MEIPASS", None)
        if meipass:
            dirs.append(meipass)                     # PyInstaller onefile
    here = os.path.dirname(os.path.abspath(__file__))
    dirs.append(here)                                # next to app.py
    dirs.append(os.path.join(here, "build"))         # dev build output
    seen = set()
    for d in dirs:
        if d and d not in seen:
            seen.add(d)
            yield d


def find_library():
    name = _default_lib_name()
    for d in _candidate_dirs():
        p = os.path.join(d, name)
        if os.path.isfile(p):
            return p
    # Fall back to letting the OS loader search its default paths.
    return name


_lib_path = find_library()
try:
    _lib = ctypes.CDLL(_lib_path)
except OSError as e:
    import sys as _sys
    print(
        "无法加载 C++ 配平库: {p}\n"
        "请确认已编译共享库 (cmake --build) 且 {n} 位于程序目录。\n"
        "原始错误: {e}".format(p=_lib_path, n=_default_lib_name(), e=e),
        file=_sys.stderr,
    )
    raise SystemExit(1)

# void che_balance(const char*, char*, int, char*, int)
_lib.che_balance.argtypes = [ctypes.c_char_p, ctypes.c_char_p,
                             ctypes.c_int, ctypes.c_char_p, ctypes.c_int]
_lib.che_balance.restype = ctypes.c_int

# void che_parse_formula(const char*, char*, int, char*, int)
_lib.che_parse_formula.argtypes = [ctypes.c_char_p, ctypes.c_char_p,
                                   ctypes.c_int, ctypes.c_char_p, ctypes.c_int]
_lib.che_parse_formula.restype = ctypes.c_int

# void che_balance_auto(const char*, char*, int, char*, int, char*, int)
_lib.che_balance_auto.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int,
                                  ctypes.c_char_p, ctypes.c_int,
                                  ctypes.c_char_p, ctypes.c_int]
_lib.che_balance_auto.restype = ctypes.c_int

_OK, _ERR_INPUT, _ERR_NOSOL, _ERR_BUF = 0, 1, 2, 3


def balance(equation):
    """Balance an equation string. Returns (ok, message)."""
    out = ctypes.create_string_buffer(8192)
    err = ctypes.create_string_buffer(1024)
    rc = _lib.che_balance(equation.encode("utf-8"), out, len(out),
                          err, len(err))
    if rc == _OK:
        return True, out.value.decode("utf-8")
    detail = err.value.decode("utf-8", "replace") or "unknown error"
    return False, detail


def balance_auto(equation):
    """Balance, auto-adding H2O/H2 for atom + charge balance.

    Returns (ok, equation, note) on success, else (False, '', error).
    """
    out = ctypes.create_string_buffer(8192)
    note = ctypes.create_string_buffer(1024)
    err = ctypes.create_string_buffer(1024)
    rc = _lib.che_balance_auto(equation.encode("utf-8"), out, len(out),
                               note, len(note), err, len(err))
    if rc == _OK:
        return True, out.value.decode("utf-8"), note.value.decode("utf-8")
    return False, "", (err.value.decode("utf-8", "replace") or "无法配平")


def parse_formula(formula):
    out = ctypes.create_string_buffer(1024)
    err = ctypes.create_string_buffer(1024)
    rc = _lib.che_parse_formula(formula.encode("utf-8"), out, len(out),
                                err, len(err))
    return rc == _OK, (out.value.decode("utf-8") if rc == _OK else
                       err.value.decode("utf-8", "replace"))


# ---------------------------------------------------------------------------
# GUI
# ---------------------------------------------------------------------------

EXAMPLES = [
    "H2 + O2 -> H2O",
    "Fe + O2 -> Fe2O3",
    "Ca(OH)2 + CO2 -> CaCO3 + H2O",
    "Al + H2SO4 -> Al2(SO4)3 + H2",
    "KMnO4 + HCl -> KCl + MnCl2 + H2O + Cl2",
    "C3H8 + O2 -> CO2 + H2O",
    "C2H5OH + O2 -> CO2",
    "H+ + OH- -> H2O",
    "MnO4^- + Fe^2+ + H+ -> Mn^2+ + Fe^3+",
]


class BalancerApp:
    def __init__(self, root):
        self.root = root
        root.title("随心配 · 化学方程式配平器")
        root.geometry("560x360")
        root.minsize(460, 300)

        pad = {"padx": 10, "pady": 6}
        self._build_header(pad)
        self._build_input(pad)
        self._build_result(pad)
        self._build_examples(pad)

        root.bind("<Return>", lambda _e: self.do_balance())

    def _build_header(self, pad):
        f = ttk.Frame(self.root)
        f.pack(fill="x", **pad)
        ttk.Label(f, text="随心配",
                  font=("Microsoft YaHei", 15, "bold")).pack(anchor="w")
        ttk.Label(f, text="化学方程式配平器  ·  核心: C++  ·  前端: Python / tkinter  ·  "
                          "箭头可用 ->  =  =>",
                  foreground="#666").pack(anchor="w")

    def _build_input(self, pad):
        f = ttk.LabelFrame(self.root, text=" 未配平方程式 ")
        f.pack(fill="x", **pad)
        self.entry = ttk.Entry(f, font=("Consolas", 12))
        self.entry.pack(fill="x", padx=8, pady=6)
        self.entry.insert(0, EXAMPLES[0])
        self.entry.bind("<FocusIn>", self._select_all)

        row = ttk.Frame(f)
        row.pack(fill="x", padx=8, pady=(0, 6))
        ttk.Button(row, text="配 平", command=self.do_balance).pack(
            side="left")
        ttk.Button(row, text="清空", command=self._clear).pack(
            side="left", padx=(8, 0))
        self.auto = tk.BooleanVar(self.root, value=False)
        ttk.Checkbutton(f, text="自动配水与氢气（电中性）",
                        variable=self.auto).pack(anchor="w", padx=8, pady=(0, 4))

    def _build_result(self, pad):
        f = ttk.LabelFrame(self.root, text=" 配平结果 ")
        f.pack(fill="both", expand=True, **pad)
        self.result = tk.Text(f, height=3, font=("Consolas", 12),
                              wrap="word", state="disabled",
                              background="#f7f7f7")
        self.result.pack(fill="both", expand=True, padx=8, pady=6)

    def _build_examples(self, pad):
        f = ttk.LabelFrame(self.root, text=" 示例 ")
        f.pack(fill="x", **pad)
        self.combo = ttk.Combobox(f, state="readonly",
                                   values=EXAMPLES)
        self.combo.pack(fill="x", padx=8, pady=6)
        self.combo.bind("<<ComboboxSelected>>", self._on_example)
        self.combo.current(0)

    # -- helpers ----------------------------------------------------------
    def _select_all(self, _e):
        self.entry.select_range(0, "end")
        self.entry.icursor("end")

    def _clear(self):
        self.entry.delete(0, "end")
        self._set_result("")
        self.entry.focus()

    def _on_example(self, _e):
        i = self.combo.current()
        if i >= 0:
            self.entry.delete(0, "end")
            self.entry.insert(0, EXAMPLES[i])

    def _set_result(self, text):
        self.result.config(state="normal")
        self.result.delete("1.0", "end")
        if text:
            self.result.insert("1.0", text)
        self.result.config(state="disabled")

    def do_balance(self):
        eq = self.entry.get().strip()
        if not eq:
            messagebox.showinfo("提示", "请先输入方程式。")
            return
        if self.auto.get():
            ok, equation, note = balance_auto(eq)
            if ok:
                self._set_result(equation + "\n（" + note + "）")
                return
            self._set_result("无法配平: " + note)
            self.root.after(0, lambda: messagebox.showerror(
                "无法配平", note))
            return
        ok, msg = balance(eq)
        if ok:
            self._set_result(msg)
        else:
            self._set_result("无法配平: " + msg)
            self.root.after(0, lambda: messagebox.showerror(
                "无法配平", msg))


def main():
    if tk is None:
        print("tkinter is not available; cannot start the GUI. "
              "Use balance() directly instead.", file=sys.stderr)
        sys.exit(1)
    root = tk.Tk()
    try:
        root.tk_call("tk", "scaling", 1.0)
    except tk.TclError:
        pass
    BalancerApp(root)
    root.mainloop()


if __name__ == "__main__":
    main()

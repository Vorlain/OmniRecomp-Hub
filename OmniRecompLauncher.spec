# -*- mode: python ; coding: utf-8 -*-

# Build an onedir runtime. The macOS app wrapper stores this complete directory
# inside Contents/Resources, keeping Python, Tcl/Tk, and all toolkits together.

a = Analysis(
    ['omni_recomp.py'],
    pathex=[],
    binaries=[],
    datas=[
        ('toolkits', 'toolkits'),
        ('emit_user_bundle.py', '.'),
    ],
    hiddenimports=['_tkinter', 'tkinter.ttk'],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[],
    noarchive=False,
    optimize=0,
)

pyz = PYZ(a.pure)

exe = EXE(
    pyz,
    a.scripts,
    [],
    exclude_binaries=True,
    name='OmniRecompRuntime',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=False,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
)

coll = COLLECT(
    exe,
    a.binaries,
    a.datas,
    strip=False,
    upx=False,
    upx_exclude=[],
    name='OmniRecompRuntime',
)

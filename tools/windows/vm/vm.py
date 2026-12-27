#!/usr/bin/env python3
"""A Windows 11 machine for tests, with no window, no sound and no network to the outside.

  vm.py create accept-license WINDOWS.iso   install Windows without questions, about 15 to 30 minutes.
                                            Only if you accept https://microsoft.com/useterms
  vm.py start [DISC.iso ...]                start it, with discs in its drives
  vm.py wait [SECONDS]                      wait until it takes commands
  vm.py run 'POWERSHELL' | run -            run a script in the desktop session and print its output
  vm.py put FILE 'C:\\path' | get 'C:\\path' FILE
  vm.py shot FILE.png                       picture of the screen
  vm.py key ret|esc|down|ctrl-alt-delete [MS]  press a key or several together. The game, slow without a
                                            graphics card, needs about 600 ms
  vm.py type 'TEXT'                         type on the keyboard, for when the agent does not answer
  vm.py stop                                shut down (kill: at once)
  vm.py save NAME | restore NAME            keep the disk of the stopped machine, or go back to it. Save it once
                                            after the installation, so that no test needs another one

The machine is in out/vm, or in LAB_VM. It has 16 processors and 14 GB, or LAB_CPUS and LAB_MEMORY.
Needs qemu, edk2-ovmf, xorriso and ffmpeg, and access to /dev/kvm.
"""
import json, os, pathlib, shutil, socket, subprocess, sys, time, urllib.error, urllib.parse, urllib.request

HERE = pathlib.Path(__file__).resolve().parent
VM = pathlib.Path(os.environ.get('LAB_VM', HERE.parents[2] / 'out/vm'))
URL = 'http://127.0.0.1:18080/'
QMP = VM / 'qmp.sock'


def qmp(command, **arguments):
    with socket.socket(socket.AF_UNIX) as s:
        s.connect(str(QMP))
        f = s.makefile('rw')
        f.readline()
        for name, args in (('qmp_capabilities', {}), (command, arguments)):
            f.write(json.dumps({'execute': name, 'arguments': args}) + '\n')
            f.flush()
            while 'event' in (answer := json.loads(f.readline())):
                pass
            if 'error' in answer:
                sys.exit(f'vm.py: {answer["error"]["desc"]}')
        return answer['return']


def running():
    try:
        qmp('query-status')
        return True
    except OSError:
        return False


def key(keys, milliseconds=100):
    qmp('send-key', keys=[{'type': 'qcode', 'data': k} for k in keys.split('-')], **{'hold-time': milliseconds})


KEYS = {' ': 'spc', '\n': 'ret', '-': 'minus', '=': 'equal', '[': 'bracket_left', ']': 'bracket_right', ';': 'semicolon',
        "'": 'apostrophe', '`': 'grave_accent', '\\': 'backslash', ',': 'comma', '.': 'dot', '/': 'slash'}
SHIFTED = dict(zip('!@#$%^&*()_+{}:"~|<>?', "1234567890-=[];'`\\,./"))


def type_text(text):  # The keyboard of the machine is the US one.
    for c in text:
        base = SHIFTED.get(c, c.lower())
        k = KEYS.get(base, base)
        key('shift-' + k if c in SHIFTED or c.isupper() else k)
        time.sleep(0.12)  # QEMU holds a key for 100 ms.


def start(discs):
    if running():
        sys.exit('vm.py: it is running')
    drives = []
    for i, disc in enumerate(discs):
        name = str(pathlib.Path(disc).resolve()).replace(',', ',,')
        drives += ['-drive', f'if=none,id=cd{i},media=cdrom,readonly=on,file={name}',
                   '-device', f'ide-cd,drive=cd{i},bus=ide.{i},bootindex={i + 2}']
    subprocess.run(
        ['qemu-system-x86_64', '-name', 'strange-machine-windows', '-daemonize', '-machine', 'q35,accel=kvm',
         '-cpu', 'host,hv_relaxed,hv_vapic,hv_spinlocks=0x1fff,hv_time', '-smp', os.environ.get('LAB_CPUS', '16') + ',sockets=1',
         '-m', os.environ.get('LAB_MEMORY', '14G'),
         '-drive', f'if=pflash,format=raw,readonly=on,file={VM}/code.fd', '-drive', f'if=pflash,format=raw,file={VM}/vars.fd',
         '-drive', f'if=none,id=disk,file={VM}/disk.qcow2,discard=unmap', '-device', 'nvme,drive=disk,serial=lab,bootindex=1',
         *drives, '-netdev', 'user,id=net,restrict=on,hostfwd=tcp:127.0.0.1:18080-:8080', '-device', 'e1000e,netdev=net',
         '-device', 'qemu-xhci', '-device', 'usb-kbd', '-device', 'usb-tablet', '-rtc', 'base=localtime',
         '-audiodev', 'none,id=quiet', '-device', 'ich9-intel-hda', '-device', 'hda-output,audiodev=quiet',
         '-vga', 'std', '-display', 'none', '-qmp', f'unix:{QMP},server=on,wait=off', '-pidfile', str(VM / 'pid')],
        check=True)


def call(method, path=None, data=None, timeout=600):
    url = URL + ('?' + urllib.parse.urlencode({'path': path}) if path else '')
    try:
        with urllib.request.urlopen(urllib.request.Request(url, data, method=method), timeout=timeout) as r:
            return r.read()
    except urllib.error.HTTPError as e:
        sys.exit('vm.py: ' + e.read().decode())


def put(file, path):  # As a stream: a disc image does not fit in memory.
    with open(file, 'rb') as f:
        request = urllib.request.Request(URL + '?' + urllib.parse.urlencode({'path': path}), f, method='PUT',
                                         headers={'Content-Length': str(os.path.getsize(file))})
        urllib.request.urlopen(request, timeout=600).read()


def wait(seconds):
    end = time.time() + seconds
    while time.time() < end:
        try:
            if urllib.request.urlopen(URL, timeout=3).read() == b'ready':
                return
        except OSError:
            pass
        time.sleep(2)
    sys.exit('vm.py: no answer')


def create(image):
    if (VM / 'disk.qcow2').exists():
        sys.exit(f'vm.py: {VM} has a machine already')
    VM.mkdir(parents=True, exist_ok=True)
    shutil.copy('/usr/share/edk2/ovmf/OVMF_CODE.fd', VM / 'code.fd')
    shutil.copy('/usr/share/edk2/ovmf/OVMF_VARS.fd', VM / 'vars.fd')
    subprocess.run(['qemu-img', 'create', '-q', '-f', 'qcow2', VM / 'disk.qcow2', '64G'], check=True)
    subprocess.run(['xorriso', '-as', 'mkisofs', '-quiet', '-J', '-r', '-V', 'UNATTEND', '-o', VM / 'unattend.iso',
                    HERE / 'autounattend.xml', HERE / 'agent.ps1'], check=True)
    start([image, VM / 'unattend.iso'])
    for _ in range(20):  # "Press any key to boot from CD". The empty disk comes first and fails.
        time.sleep(1)
        key('ret')


def main():
    args = sys.argv[1:]
    match args:
        case ['create', 'accept-license', image]: create(image)
        case ['start', *discs]: start(discs)
        case ['wait', *seconds]: wait(int(seconds[0]) if seconds else 180)
        case ['run', script]:
            print(call('POST', data=(sys.stdin.read() if script == '-' else script).encode()).decode(), end='')
        case ['put', file, path]: put(file, path)
        case ['get', path, file]: pathlib.Path(file).write_bytes(call('GET', path))
        case ['shot', file]:
            qmp('screendump', filename=str(VM / 'shot.ppm'))
            time.sleep(0.3)
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', VM / 'shot.ppm', file], check=True)
        case ['key', keys, *hold]: key(keys, *map(int, hold))
        case ['type', text]: type_text(text)
        case ['save' | 'restore' as action, name]:
            if running():
                sys.exit('vm.py: stop it first')
            subprocess.run(['qemu-img', 'snapshot', '-c' if action == 'save' else '-a', name, VM / 'disk.qcow2'], check=True)
        case ['stop']: qmp('system_powerdown')
        case ['kill']: qmp('quit')
        case _: sys.exit(__doc__)


main()

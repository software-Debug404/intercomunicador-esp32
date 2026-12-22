"""Tarefas do VS Code para os dois sketches do intercomunicador, no macOS."""
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys

BASE = Path(__file__).resolve().parent.parent
CACHE = Path.home() / "Library/Caches/Intercomunicador-ESP32"
CLI = (shutil.which("arduino-cli") or
       next((p for p in ("/opt/homebrew/bin/arduino-cli", "/usr/local/bin/arduino-cli")
             if os.access(p, os.X_OK)), None))
FQBN = "esp32:esp32:esp32doit-devkit-v1:UploadSpeed=115200"
EXEMPLOS = ("TesteUSB", "Alcance")


def portas_usb():
    dados = json.loads(subprocess.check_output([CLI, "board", "list", "--json"]))
    portas = []
    for item in dados.get("detected_ports", []):
        porta = item["port"]
        caminho = porta["address"]
        props = porta.get("properties", {})
        if (porta.get("protocol") == "serial" and caminho.startswith("/dev/cu.")
                and (props.get("vid") or "usb" in caminho.lower()
                     or caminho.startswith(("/dev/cu.SLAB", "/dev/cu.wch")))):
            portas.append(caminho)
    return sorted(set(portas))


def escolher_porta():
    portas = portas_usb()
    if not portas:
        sys.exit("Nenhuma porta USB serial. Conecte a placa com um cabo de dados e tente novamente.")
    if len(portas) == 1:
        return portas[0]
    for i, porta in enumerate(portas, 1):
        print(f"{i}. {porta}")
    n = input("Qual é a porta do ESP32? Digite o número ou Enter para cancelar. ").strip()
    if not n.isdigit() or not 1 <= int(n) <= len(portas):
        sys.exit("Seleção cancelada.")
    return portas[int(n) - 1]


def monitor(porta):
    print(f"Monitor em {porta} a 115200 baud. Ctrl+C para liberar a porta.", flush=True)
    os.execv(CLI, [CLI, "monitor", "-b", FQBN, "-p", porta, "--config", "baudrate=115200"])


def configurar_editor():
    # O Arduino compila um arquivo .ino.cpp temporário. Entregue ao editor
    # as mesmas opções de C++ e os mesmos cabeçalhos para o .ino editável.
    comandos = []
    for nome in EXEMPLOS:
        banco = CACHE / nome / "compile_commands.json"
        if not banco.exists():
            continue
        arquivo = str(BASE / nome / (nome + ".ino"))
        entrada = next(x for x in json.loads(banco.read_text())
                       if x["file"].endswith("/" + nome + ".ino.cpp"))
        opcoes = []
        for arg in entrada["arguments"][1:]:
            if arg.startswith("@"):
                opcoes.extend(shlex.split(Path(arg[1:]).read_text()))
            else:
                opcoes.append(arg)
        args = [entrada["arguments"][0], "-x", "c++"]
        itens = iter(opcoes)
        prefixo = ""
        for arg in itens:
            if arg == "-iprefix":
                prefixo = next(itens)
            elif arg == "-iwithprefixbefore":
                args.append("-I" + str(Path(prefixo) / next(itens)))
            elif arg.startswith(("-I", "-D", "-U", "-std=")):
                args.append(arg)
        # A distribuição inclui algumas pastas opcionais ausentes neste kit.
        args = [a for a in args if not a.startswith("-I") or Path(a[2:]).is_dir()]
        versoes = [a for a in args if a.startswith("-std=")]
        if versoes:
            args = [a for a in args if not a.startswith("-std=")]
            args.append(versoes[-1].replace("++2a", "++20").replace("++2b", "++23"))
        comandos.append({"directory": str(BASE / nome), "file": arquivo,
                         "arguments": args + ["-c", arquivo]})
    destino = BASE / ".vscode/compile_commands.json"
    dados = json.dumps(comandos, indent=2, ensure_ascii=False) + "\n"
    if comandos and (not destino.exists() or destino.read_text() != dados):
        destino.write_text(dados)


def compilar(nome):
    print(f"Compilando {nome}.ino para DOIT ESP32 DEVKIT V1...", flush=True)
    pasta = str(CACHE / nome)
    subprocess.run([CLI, "compile", "-b", FQBN, "--jobs", "5", "--build-path",
                    pasta, str(BASE / nome)], check=True)
    return pasta


def main():
    if not CLI:
        sys.exit("Arduino CLI não encontrado. Consulte a instalação no README.md.")
    if len(sys.argv) < 2:
        sys.exit("Escolha uma tarefa em Terminal → Executar Tarefa.")
    acao, *parametros = sys.argv[1:]
    if acao == "verificar":
        for nome in EXEMPLOS:
            compilar(nome)
        configurar_editor()
        print("TesteUSB e Alcance compilados. Nenhuma placa foi gravada.")
        return
    if acao == "portas":
        print("\n".join(portas_usb()) or "Nenhuma porta USB serial detectada.")
        return
    if acao == "monitor":
        monitor(escolher_porta())
    if acao not in ("compilar", "gravar") or not parametros:
        sys.exit("Escolha uma tarefa de compilação ou gravação do ESP32.")
    nome = parametros[0]
    if nome not in EXEMPLOS:
        if acao != "compilar":
            sys.exit("Selecione TesteUSB ou Alcance.")
        ativo = Path(nome).resolve()
        if ativo not in [BASE / n / (n + ".ino") for n in EXEMPLOS]:
            sys.exit("Abra TesteUSB.ino ou Alcance.ino no editor antes de compilar.")
        nome = ativo.parent.name
    porta = escolher_porta() if acao == "gravar" else None
    pasta = compilar(nome)
    configurar_editor()
    if porta:
        print(f"Gravando {nome} em {porta}...", flush=True)
        subprocess.run([CLI, "upload", "-b", FQBN, "-p", porta, "--verify",
                        "--build-path", pasta, str(BASE / nome)], check=True)
        monitor(porta)
    print("Compilação concluída. Nada foi gravado na placa.")


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as erro:
        if "upload" in erro.cmd:
            print("Verifique o cabo e feche o monitor serial com Ctrl+C. Se travar em Connecting, use BOOT.")
        sys.exit(erro.returncode)
    except (KeyboardInterrupt, EOFError):
        sys.exit("Cancelado.")

#!/usr/bin/env bash
# Compila o jogo uma vez e abre servidor e cliente no mesmo computador.
# Cada um roda na sua própria pasta (run/servidor e run/cliente), então cada um
# grava o seu próprio recordes.csv, mas os dois usam o mesmo executável e a mesma
# pasta resources (via link simbólico).
#
# Uso: ./jogar.sh            -> abre servidor e cliente
#      ./jogar.sh servidor   -> abre só o servidor
#      ./jogar.sh cliente    -> abre só o cliente
set -euo pipefail

RAIZ="$(cd "$(dirname "$0")" && pwd)"
BUILD="$RAIZ/build"
JOGO="$BUILD/Test"

# 1) compila (configura o CMake na primeira vez)
if [ ! -f "$BUILD/CMakeCache.txt" ]; then
    cmake -S "$RAIZ" -B "$BUILD"
fi
cmake --build "$BUILD" -j"$(nproc)"

# 2) garante as pastas de execução, com resources apontando para a pasta do repositório
for papel in servidor cliente; do
    mkdir -p "$RAIZ/run/$papel"
    ln -sfn ../../resources "$RAIZ/run/$papel/resources"
done

# 3) abre um papel: roda dentro da pasta dele e prefixa a saída com [servidor]/[cliente]
abrir() {
    local papel="$1"
    (
        cd "$RAIZ/run/$papel"
        # stdbuf -oL: imprime linha a linha (sem isso o printf fica preso no buffer do pipe)
        stdbuf -oL -eL "$JOGO" 2>&1 | sed -u "s/^/[$papel] /"
    ) &
}

# Ctrl+C fecha os dois jogos
trap 'kill 0' INT TERM

case "${1:-ambos}" in
    servidor) abrir servidor ;;
    cliente)  abrir cliente ;;
    ambos)
        abrir servidor
        sleep 1          # o servidor precisa estar ouvindo antes do cliente conectar
        abrir cliente
        ;;
    *) echo "Uso: $0 [servidor|cliente]"; exit 1 ;;
esac

wait

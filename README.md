# 🐧 PenGuin

> 🏆 **Projeto premiado como "Melhor Desafio Técnico"** no Projeto Integrador de Ciência da Computação.

**PenGuin** é um jogo educacional 2D multiplayer em rede local (LAN) inspirado na dinâmica do clássico *Gartic*, desenvolvido com o objetivo de incentivar a prática e o aprendizado da língua inglesa de forma interativa e divertida.

---

## 🎮 Como Funciona

O jogo funciona de forma cooperativa entre dois jogadores conectados na mesma rede local, assumindo papéis complementares:

* **🎨 Cliente (Desenhista):** Recebe uma palavra ou frase secreta em inglês e precisa ilustrá-la na tela para sua dupla.
* **🔍 Servidor (Adivinhador):** Visualiza o desenho sendo feito em tempo real e deve tentar adivinhar a palavra ou frase correspondente em inglês.

---

## 🛠️ Arquitetura e Tecnologias  

O projeto foi construído inteiramente em baixo nível para explorar conceitos fundamentais de redes de computadores, concorrência e computação gráfica:

* **Linguagem:** C
* **Biblioteca Gráfica:** [Allegro 5](https://liballeg.org/) (renderização 2D, interface gráfica, captura de eventos de mouse/teclado e sistema de *Recordes*).
* **Comunicação em Rede:** Sockets TCP/IP (compatível com **Winsock** no Windows e **POSIX Sockets** no Linux).
* **Concorrência:** Multithreading (garantindo que a renderização gráfica da tela e a troca de pacotes pela rede ocorram simultaneamente sem travamentos).
* **Multiplataforma:** Compatível com **Linux** e **Windows**.

---

## ⚠️ Requisitos de Rede (Importante)

Por utilizar comunicação direta via sockets locais:
* Os dois computadores precisam estar conectados **na mesma rede local (LAN / mesmo Wi-Fi)**.
* O jogador que assumir o papel de **Servidor (Adivinhar)** deve iniciar a partida primeiro para exibir seu endereço de IP local na tela.
* O jogador **Cliente (Desenhar)** deve inserir o IP exibido na tela do servidor para estabelecer a conexão.

---

## 🚀 Como Compilar e Executar

### Pré-requisitos
Certifique-se de ter um compilador C (`GCC` ou `MinGW`) e a biblioteca **Allegro 5** instalados no seu sistema operacional.

### No Linux
```bash
# Clone o repositório
git clone [https://github.com/Kelly-Almeida/PenGuin.git](https://github.com/Kelly-Almeida/PenGuin.git)
cd PenGuin

# Exemplo de compilação (ajuste conforme os arquivos fonte do projeto)
gcc *.c -o penguin -lallegro -lallegro_font -lallegro_ttf -lallegro_primitives -lallegro_image -lpthread

# Execute o jogo
./penguin

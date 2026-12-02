# Gladiadores do Cálculo

Jogo 2D em C com Allegro 5. Você é um gladiador numa arena e precisa resolver contas de matemática acertando a lança no escudo com a resposta certa, enquanto foge de um leão.

Projeto Integrador do 2º semestre, Senac SP.

## Equipe

- Arthur Santana
- Davi Albuquerque
- Kamilie Mendonça

Professor: Mario Leandro Pires Toledo

## Como instalar (só jogar)

1. Abra a aba **Releases** aqui no GitHub (coluna da direita).
2. Na versão mais recente, baixe o arquivo `InstaladorGladiadores.msi`.
3. Dê duplo clique no arquivo e siga o assistente.
4. Abra o jogo pelo atalho da Área de Trabalho ou do Menu Iniciar.

O jogo é instalado em `C:\Program Files\Projeto Integrador Senac\Gladiadores do Calculo`. Para desinstalar, vá em **Configurações → Aplicativos**.

Como o instalador não é assinado, o Windows pode mostrar o aviso do SmartScreen. Clique em **Mais informações → Executar assim mesmo**.

## Como jogar

Uma equação aparece no quadro no centro da tela e quatro escudos mostram as respostas. Lance a lança no escudo certo antes que o tempo acabe.

| Tecla | Ação |
|---|---|
| A / D | Andar |
| Espaço | Pular |
| Mouse | Mirar |
| Botão esquerdo | Atirar a lança |
| ESC | Pausar |
| F11 | Tela cheia |

### Regras

- A partida começa com 60 segundos e 5 vidas.
- Resposta certa: +100 pontos e ganha tempo extra (de 5 a 7 segundos, menos conforme o nível sobe).
- Resposta errada: perde 7 segundos e 1 vida.
- O leão tira 1 vida quando encosta em você (no máximo 1 vez por segundo). Dá para pular por cima dele.
- Acertar o leão 17 vezes derrota ele: +50 pontos, +5 segundos e recupera 1 vida.
- A cada 3 acertos o nível sobe (até o 10). Em níveis altos as contas ficam maiores, aparecem equações de 1º grau e as respostas erradas chegam mais perto da certa.
- O jogo acaba quando o tempo ou as vidas chegam a zero.
- O recorde vale só enquanto o jogo está aberto, ele zera ao fechar.

## Como compilar (para ler ou editar o código)

Requisitos:

- Windows com Visual Studio 2022 ou mais novo (com o desenvolvimento para desktop em C++)
- Pacotes NuGet do Allegro (restaurados automaticamente ao abrir a solução)

Passo a passo:

1. Abra `projeto pi.sln` no Visual Studio.
2. Se pedir, clique com o botão direito na solução → **Restaurar Pacotes NuGet**.
3. Selecione **Release | x64**.
4. Compile e rode com **Ctrl+F5**.

O projeto usa o toolset **v145**. Se aparecer o erro `MSB8020` (ferramentas de build não encontradas), troque em **Propriedades do projeto → Geral → Conjunto de ferramentas da plataforma** pelo que estiver instalado na sua máquina.

Os arquivos do jogo (imagens, fonte e a pasta `fundo_frames`) são carregados por caminho relativo. Rodando pelo Visual Studio, eles são lidos da pasta `projeto pi`.

## Estrutura

| Arquivo | O que faz |
|---|---|
| `main.c` | Laço principal, partida, pontuação e pause |
| `jogador.c/h` | Movimento, pulo e animação do gladiador |
| `inimigo.c/h` | Leão: movimento, ataque e vida |
| `tiro.c/h` | Lança arremessável e animação de impacto |
| `equacao.c/h` | Geração das contas por nível |
| `alternativa.c/h` | Escudos com as respostas |
| `tempo.c/h` | Relógio da partida |
| `menu.c/h` | Menu principal e tela de fim de jogo |
| `pause.c/h` | Menu de pausa |
| `creditos.c/h` | Tela de créditos |
| `fundo.c/h` | Fundo animado da arena |
| `tela.c/h` | Escala da janela e tela cheia |
| `jogo.c/h` | Vidas e alerta de vida baixa |
| `InstaladorGladiadores` | Projeto do instalador (.msi) |

## Ferramentas

- Linguagem C
- Allegro 5.2 (NuGet)
- Visual Studio

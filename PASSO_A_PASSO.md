# Auto Decorador — passo a passo (Windows 64 bits, para quem nunca fez um mod)

Este guia leva você do zero até o mod funcionando no seu Geometry Dash do PC. Você **não precisa instalar compilador nem programar**: o GitHub compila o mod para você, de graça, na nuvem.

> **Aviso honesto:** testei o "cérebro" do mod (detectar estruturas, gerar decoração, aprender estilos) e o código da interface compila numa simulação do Geode, mas **não consegui rodar dentro do Geometry Dash**. Pode aparecer um erro de compilação ou um detalhe estranho no jogo. O passo 8 explica como me mandar o erro para eu corrigir rápido.

**O que mudou nesta versão:** o erro "Mod autodeco.decorador is made for Geode version 5.6.0 but you have 6.1.0" era meu. O Geode mais recente hoje é o **6.1.0** (para o Geometry Dash **2.2091**) e o build exige que o número `"geode"` do `mod.json` seja **exatamente igual** ao do Geode usado na compilação. Eu tinha deixado 5.6.0 por engano; agora está **6.1.0**. Também adaptei o código às mudanças do Geode 6 e deixei o build só para **Windows 64 bits**. Se você já subiu os arquivos antes, **suba tudo de novo** (passo 8, "Como atualizar"): os arquivos com o mesmo nome são substituídos.

---

## 1. Instale o Geode no seu Geometry Dash

O Geode é o programa que carrega mods no GD. Use a versão **mais recente** do Geode: precisa ser a **6.1.0 ou mais nova**, que funciona com o Geometry Dash **2.2091** (a Steam atualiza o jogo sozinha).

1. Abra **geode-sdk.org** e baixe o instalador para Windows.
2. Execute, escolha a pasta do Geometry Dash (Steam) e instale.
3. Abra o jogo uma vez: deve aparecer o botão do Geode no menu. Se o botão → *Mods* abrir sem erros, o passo 1 acabou.

## 2. Crie uma conta e um repositório no GitHub

1. Entre em **github.com** → *Sign up* (grátis) e confirme o e-mail.
2. Clique no **+** (canto superior direito) → *New repository*.
3. Nome: `autodeco`. Marque **Public** (compilação grátis e ilimitada). Clique *Create repository*.

## 3. Envie os arquivos do mod

1. Descompacte o `.zip` que eu te enviei. Entre na pasta `autodeco-mod`: dentro dela devem aparecer `mod.json`, `CMakeLists.txt`, `src`, `.github`, etc.
2. No repositório, clique em *uploading an existing file*.
3. Abra a pasta `autodeco-mod`, aperte **Ctrl+A** (selecionar tudo) e **arraste tudo** para a página do GitHub. (Arraste o *conteúdo* da pasta, não a pasta em si.)
4. Espere o envio terminar e clique em **Commit changes**.
5. **Confira a lista do repositório.** Deve ter: uma linha **`.github/workflows`**, uma pasta **`src`**, e os arquivos `mod.json`, `CMakeLists.txt`, `about.md`, `logo.png`, `PASSO_A_PASSO.md`.
   - O GitHub mostra `.github/workflows` **numa linha só** (é a pasta `.github` com a `workflows` dentro). Isso é normal. A `src` é outra pasta, separada, no mesmo nível.
   - Se a `.github/workflows` não aparecer: *Add file → Create new file*, digite no nome `.github/workflows/build.yml`, cole o conteúdo do arquivo `build.yml` e clique *Commit changes*.

## 4. Espere o GitHub compilar

1. Clique na aba **Actions**. Se pedir para habilitar workflows, clique em **I understand… enable**.
2. Aparece a execução **Compilar o mod** (bolinha amarela = rodando; leva de 5 a 20 minutos).
3. Quando ficar **verde ✔**, clique nela e role até o final: seção **Artifacts**. Baixe **AutoDecorador-Windows**. É um `.zip` com o arquivo **`autodeco.decorador.geode`** dentro.
4. O aviso amarelo "Node.js 20 is deprecated" é só um aviso do GitHub: ignore. Só o **✖ vermelho** importa.
5. Se ficar **vermelho ✖**, veja o passo 8.

## 5. Instale o mod

1. Copie o arquivo `autodeco.decorador.geode` para a pasta `geode\mods` dentro da pasta do Geometry Dash (Steam → botão direito no GD → *Gerenciar* → *Procurar arquivos locais*). Ou, com o jogo aberto, **arraste o arquivo para a janela do jogo** e confirme.
2. Abra o jogo → botão do Geode → *Mods*. **Auto Decorador** deve aparecer ativado. Se aparecer um erro vermelho nele, clique nele e veja a mensagem (me envie).

## 6. Teste em 10 minutos (roteiro)

1. *Create* → *New* → abra o editor de um nível novo.
2. Construa um layout simples: uma **plataforma de 10 blocos**, **2 espinhos** em cima dela, uma **rampa** colada na ponta, e mais longe **um bloco solto**, **uma serra** e **dois espinhos separados**.
3. Selecione a plataforma inteira com a ferramenta de seleção (arraste um retângulo).
4. Clique no botão **Deco** (lado esquerdo do editor, mais ou menos no meio). Sem seleção ele avisa para selecionar primeiro.
5. No pop-up:
   - **Estilo** (setas): vem com 3 estilos simples (Cristais, Engrenagens, Pixel) + os que você aprender.
   - **Paleta** (setas), **Sortear cores**, ou digite 4 cores em hexadecimal (ex.: `FF2BD6`) e clique em **Atualizar previa**.
   - **Densidade** e **Tamanho**; **Na frente** (decoração à frente do gameplay; desligado = atrás).
   - **BPM** (opcional): o BPM da música; o mod cria pulsos de cor na batida (aproximado, velocidade 1x).
   - **Gerar de novo** muda a semente: mesma estrutura, outra variação.
   - A **prévia** (caixa à esquerda) mostra sua seleção em cinza e a decoração colorida.
6. Clique em **Aplicar**. Aparece um resumo.
7. Para ver tudo: use as setas de camada do editor até **ALL** ou **50**. Teste o nível (**Play**): as **cores aparecem ao jogar**, porque usam Color Triggers.
8. Confirme que dá para atravessar a decoração (todos os objetos criados têm **No Touch**).
9. Repita com o **bloco solto**, a **serra** e os **espinhos separados**: cada um recebe decoração própria. A plataforma com rampa e espinhos colados é uma **estrutura**: a decoração segue o contorno inteiro.

## 7. Aprender o estilo de outro nível (ex.: Limbo)

1. Deixe o nível de exemplo disponível no seu jogo, de um destes jeitos:
   - **Baixar:** busque o nível no jogo e clique em *Download* na página dele (aparece na lista como `Baixado: …`).
   - **Copiar:** se o criador permitir cópia, copie (aparece como `Meu: …`).
   - **Abrir no editor:** abra a cópia no editor e **salve** (aparece como `Aberto no editor: …`).
2. No editor do **seu** nível: selecione algo → **Deco** → **Aprender estilo**.
3. Digite parte do nome (ex.: `Limbo`) → **Buscar** → use as setas até o nível certo → dê um nome ao estilo → **Aprender**.
4. O mod mostra quantos motivos aprendeu. O estilo fica salvo, aparece nas setas de **Estilo** e vale para qualquer nível. Ele usa as cores do nível de exemplo, mas você pode trocar.

Como funciona: o mod separa o **layout** do **enfeite** (objetos de decoração perto das bordas), guarda só **padrões** (formas, tamanhos, rotações, espaçamento, cores) e na hora de decorar monta **variações** nas suas peças. Ele **não copia** o nível. Mesmo assim, use como inspiração e dê crédito ao criador.

## 8. Quando der erro (e como trocar arquivos no GitHub)

**Como me mandar um erro de compilação:** Actions → clique na execução vermelha → clique no job **Windows** → clique no passo vermelho → use a lupa (*Search logs*) e procure **error**. Copie as linhas com `error` (e umas 5 linhas antes) e me envie.

**Como atualizar os arquivos que já estão no GitHub** (vou te mandar um `.zip` novo sempre que corrigir algo; o jeito mais fácil é subir tudo de novo):
0. Descompacte o `.zip` novo, entre na pasta `autodeco-mod`, aperte **Ctrl+A** e **arraste tudo** para *Add file → Upload files* do repositório, depois *Commit changes*. Arquivos com o mesmo nome são substituídos.

**Ou, para trocar um arquivo só:**
1. Entre na pasta do arquivo no GitHub (ex.: `src`).
2. *Add file → Upload files* e arraste o arquivo novo (**mesmo nome**; ele substitui o antigo).
3. *Commit changes*. A compilação recomeça sozinha.
Para o `build.yml`: entre em `.github/workflows` → `build.yml` → ícone de lápis (*Edit*) → **Ctrl+A**, cole o conteúdo novo → *Commit changes*. Faça igual com o `mod.json` (fica na raiz do repositório).

**Depois de trocar, a compilação recomeça sozinha.** Se não recomeçar: *Actions* → *Compilar o mod* → *Run workflow*.

| Problema | O que fazer |
|---|---|
| Actions fica **vermelho ✖** | Siga "Como me mandar um erro" acima. |
| Erro "Mod ... is made for Geode version X but you have Y SDK installed" | O número em `"geode"` do `mod.json` tem que ser **igual** ao Y da mensagem. No GitHub: `mod.json` → lápis → troque o número → *Commit changes*. |
| Erro "class member cannot be redeclared" | Geode antigo no `mod.json`. Coloque a versão mais recente em `"geode"` (hoje 6.1.0). |
| Mod não carrega e o Geode diz que precisa de versão mais nova | Atualize o Geode (instalador em geode-sdk.org) e o Geometry Dash. |
| Mod não aparece em *Mods* | Arquivo fora de `geode\mods`, ou GD/Geode desatualizado. |
| Botão **Deco** não aparece | Feche e abra o editor; confirme que o mod está ativado. |
| *Aplicar* diz que a função não existe | Sua versão do GD/Geode é diferente da esperada: me diga as versões. |
| Estilo aprendido sai vazio | O nível de exemplo precisa ter decoração perto de blocos/espinhos e ter sido baixado/copiado. Tente outro nível. |
| Lag ou objetos demais | Diminua **Densidade** (limite de 2500 objetos por aplicação). |

**Como desfazer uma aplicação:** tudo fica na **camada 50**. Mostre só a camada 50, selecione tudo e delete. (Evite selecionar decoração antiga junto com o layout.)

## 9. O que o mod faz e o que não faz

- Decora **só** blocos, rampas (inclusive as mais inclinadas), espinhos de todos os tamanhos e serras.
- Tudo criado vai na **camada 50 do editor**, com **No Touch**, e só usa **Color Triggers** e **Pulse Triggers**.
- Cores: canais **940 a 943** (se o seu nível já usa esses canais, me avise para trocar).
- Não analisa o áudio de verdade: o pulso usa o BPM que você digitar.
- A prévia é esquemática (retângulos coloridos), não os sprites reais.

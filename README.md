# PS3 TYPING MASTER

Treinador de digitação nativo para PlayStation 3, com foco em aulas progressivas, posicionamento correto dos dedos, prática guiada e desafios de velocidade.

## Plataforma-alvo
- PlayStation 3 (incluindo Super Slim)
- HFW 4.93 + HEN como ambiente de teste
- Resolução-alvo: 1280x720 (com fallback para a resolução ativa)
- Aplicativo nativo em C com PSL1GHT; sem navegador ou HTML

## Entrada
- Controle DualShock 3 para navegar pelos menus
- Teclado USB
- Teclado Bluetooth: suporte planejado, sujeito a validação no hardware/firmware; o projeto não vai declarar compatibilidade até testar
- O teclado físico será usado nos exercícios de digitação

## Identidade visual
Gaming Edition: interface escura, detalhes neon roxo/ciano, níveis, XP, sequência de acertos, medalhas e estatísticas.

## Módulos planejados
1. Início e perfil local
2. Academia: aulas em sequência
3. Guia de dedos: mãos ilustradas e teclas por dedo
4. Prática: exercícios com destaque da próxima tecla
5. Desafios: velocidade (PPM), precisão e erros
6. Conquistas e histórico local
7. Configurações: layout de teclado e áudio/interface

## Etapas
- [ ] Fase 0 — validar toolchain e gerar um PKG mínimo que abra e saia com segurança
- [ ] Fase 1 — interface principal Gaming Edition em 720p
- [ ] Fase 2 — leitura de teclado e navegação pelo controle
- [ ] Fase 3 — aulas de posicionamento dos dedos e fileiras do teclado
- [ ] Fase 4 — exercícios, PPM, precisão e estatísticas
- [ ] Fase 5 — salvar progresso localmente e testar no PS3

## Regras de desenvolvimento
- Cada fase deve gerar um artefato testável antes de adicionar novos recursos.
- START e uma saída segura devem estar disponíveis para evitar travamentos na navegação.
- Não substituir arquivos existentes sem revisar seu conteúdo.
- Não afirmar que USB/Bluetooth funciona até compilar e testar no console.

## Compilação
O Makefile e o workflow do GitHub Actions serão adicionados após a Fase 0 definir a versão do SDK PSL1GHT e o processo de empacotamento usado pelo projeto.

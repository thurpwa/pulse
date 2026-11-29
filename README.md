# Pulse

um monitor de sistema que fica ali no cantinho da tela, mostrando o consumo do pc sem precisar abrir o gerenciador de tarefas.

a ideia é ser pequeno, discreto e não virar mais um programa gastando memória à toa.

## o que já tem por aqui?

por enquanto, o projeto tá começando. a primeira versão vai focar no básico:

- [ ] mostrar o uso da CPU
- [ ] mostrar o uso da RAM
- [ ] overlay flutuante
- [ ] opacidade configurável (80% por padrão)
- [ ] ficar sempre no topo
- [ ] atualizar os números sem travar a janela

nada de GPU, rede e mil gráficos logo de cara. se o básico funcionar bem, já tá ótimo.

## tecnologias

- C++17
- Win32 API
- MinGW-w64 / w64devkit

## compilando

com o MinGW-w64 ou w64devkit no PATH, é só rodar:

```bash
bash build.sh
```

o executável vai aparecer em `build/pulse.exe`.

## configurações

as opções iniciais ficam em `config/settings.json`. por enquanto, o projeto ainda tá em desenvolvimento e algumas opções podem não estar ligadas no código.

## sobre

feito por [thurpwa](https://github.com/thurpwa).

esse projeto é principalmente pra portfólio e aprendizado. sem promessa de atualização constante, sem drama. :)

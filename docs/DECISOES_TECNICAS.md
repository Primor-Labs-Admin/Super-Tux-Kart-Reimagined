# Decisões técnicas

1. **Nada do Crash Team Racing no repositório.** A pilotagem se inspira no gênero, com código e valores próprios. O jogo é distribuído de graça e precisa ser todo livre.
2. **Rede fica no original.** Servidores oficiais simulam o SuperTuxKart 1.5; física diferente dessincronizaria a partida.
3. **O HD não toca na simulação.** O teste `tests/compara_hd.py` confere.
4. **Nada de objetos inventados.** Relva só onde a pista já pinta grama; relevo e detalhe saem da textura do jogo.
5. **A IA usa as mesmas regras.** Ela derrapa, ganha turbo e usa habilidade. Exceções: não salta com o botão e não usa a habilidade de salto, porque não sabe onde cairia.
6. **Gravidade maior só com chão perto.** Sobre vãos vale a original, para os saltos das pistas continuarem alcançando o outro lado.
7. **O pacote leva só as diferenças.** Os créditos e licenças do jogo oficial ficam intactos.
8. **Correção no original.** `xml_characteristic.cpp` lia um valor não iniciado em ajustes relativos de curvas (como o raio de giro); o bloco `<arcade>` depende disso.

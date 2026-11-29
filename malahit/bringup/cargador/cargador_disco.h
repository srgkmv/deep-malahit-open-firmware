#ifndef MALAHIT_CARGADOR_DISCO_H
#define MALAHIT_CARGADOR_DISCO_H

/* The bootloader's recovery USB disk (step 84): never returns - the PC's
 * Eject or a knob restarts the radio, the power button switches it off. */
void cargador_disco(void) __attribute__((noreturn));

#endif /* MALAHIT_CARGADOR_DISCO_H */

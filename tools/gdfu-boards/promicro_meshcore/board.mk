MCU_SUB_VARIANT = nrf52840
CFLAGS += -DDEVICE_NAME='"PROM_MC_DFU"'
CFLAGS += -DGDFU_BOARD_ID=2

# GFSK radio: GFSK_DFU_REPEATER=1 (receiver, profile compiled in) or GFSK_DFU_COMPANION=1 (sender, profile chosen at runtime).
ifeq ($(GFSK_DFU_REPEATER),1)
CFLAGS += -DGFSK_DFU_REPEATER=1
endif
ifeq ($(GFSK_DFU_COMPANION),1)
CFLAGS += -DGFSK_DFU_COMPANION=1
endif

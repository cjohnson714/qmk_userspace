OLED_ENABLE = yes

# Double letters come from switches that flicker open for a moment while held. With this debounce a
# press is sent the moment the switch closes, but a release only once the switch has stayed open for
# DEBOUNCE ms (config.h), so a flicker can never turn into a second press.
DEBOUNCE_TYPE = asym_eager_defer_pk
# Size: two safe GCC code-generation flags that save ~250 bytes on the Pro Micro (no behaviour change).
# They are AVR-only, so an RP2040 build (CONVERT_TO=...) leaves them out.
ifeq ($(strip $(CONVERT_TO)),)
    EXTRAFLAGS += -fno-move-loop-invariants -mstrict-X
endif

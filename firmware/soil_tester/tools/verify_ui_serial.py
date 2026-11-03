"""Verify current UI controls; sensor read is opt-in; idle wait is skipped here."""
from verify_controls_serial import main

if __name__ == "__main__":
    main(default_skip_idle=True)

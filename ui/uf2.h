
enum uf2_result_e {
  UF2_LOADED = 0,
  UF2_WRONG_PLATFORM,
  UF2_BAD,
  UF2_INVALID_BOOTLOADER,
  UF2_FAILED_TO_OPEN,
  UF2_ERASE_FAILED,
  UF2_UNKNOWN,
};


enum uf2_result_e load_application_from_uf2(const char *filename);


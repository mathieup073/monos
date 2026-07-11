#include "include/types.h"

EFIAPI EFI_STATUS efi_main(
    EFI_HANDLE ImageHandle,
    EFI_SYSTEM_TABLE *SystemTable
)
{
    (void)ImageHandle;

    CHAR16 message[] =
    {
        'M', 'o', 'n', 'O', 'S', ' ',
        'A', 'R', 'M', '6', '4',
        '\n',
        0
    };

    if (SystemTable == NULL || SystemTable->ConOut == NULL)
    {
        while (1)
        {
            __asm__("wfe");
        }
    }

    SystemTable->ConOut->OutputString(
        SystemTable->ConOut,
        message
    );

    while (1)
    {
        __asm__("wfe");
    }

    return EFI_SUCCESS;
}
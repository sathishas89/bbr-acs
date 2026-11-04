/** @file

  Copyright (c) 2026, Arm Ltd. All rights reserved.<BR>

  This program and the accompanying materials are licensed and made available
  under the terms and conditions of the BSD License which accompanies this
  distribution.  The full text of the license may be found at
  http://opensource.org/licenses/bsd-license.php

  THE PROGRAM IS DISTRIBUTED UNDER THE BSD LICENSE ON AN "AS IS" BASIS,
  WITHOUT WARRANTIES OR REPRESENTATIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED.

**/
/*++

Module Name:
  FfaComplianceTestMain.c

Abstract:
  Invokes the FF-A compliance checks and reports their combined result.

--*/

#include <Uefi.h>

#include <Library/PrintLib.h>
#include <Library/UefiApplicationEntryPoint.h>
#include <Library/UefiLib.h>

#include "FfaComplianceTest.h"

/**
  Writes a formatted message to the UEFI console.

  @param[in] Format  The Unicode format string.
  @param[in] ...     The format arguments.
**/
VOID
FfaComplianceTestLog (
  IN CONST CHAR16  *Format,
  ...
  )
{
  VA_LIST  Marker;
  CHAR16   Buffer[1024];

  VA_START (Marker, Format);
  UnicodeVSPrint (Buffer, sizeof (Buffer), Format, Marker);
  VA_END (Marker);
  Print (L"%s", Buffer);
}

typedef
EFI_STATUS
(EFIAPI *FFA_COMPLIANCE_CHECK)(
  VOID
  );

STATIC CONST FFA_COMPLIANCE_CHECK  mComplianceChecks[] = {
  FfaComplianceTestVersionCheck
};

/**
  Runs the standalone FF-A compliance application without arguments.

  @param[in] ImageHandle  The application's image handle.
  @param[in] SystemTable  The UEFI system table.

  @retval EFI_SUCCESS    At least one PASS, no FAIL or INCONCLUSIVE.
  @retval EFI_NOT_FOUND  All checks were skipped.
  @retval EFI_NOT_READY  No checks failed, but a result was inconclusive.
  @return                The first compliance check failure, if any.
**/
EFI_STATUS
EFIAPI
FfaComplianceTestMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS    Status;
  EFI_STATUS    CheckStatus;
  UINTN         Index;
  UINTN         Passed;
  UINTN         Failed;
  UINTN         Skipped;
  UINTN         Inconclusive;
  CONST CHAR16  *Result;

  (VOID)ImageHandle;
  (VOID)SystemTable;

  Status       = EFI_SUCCESS;
  Passed       = 0;
  Failed       = 0;
  Skipped      = 0;
  Inconclusive = 0;

  FfaComplianceTestLog (L"Running EBBR FF-A Version Compatibility Test\n\n");
  for (Index = 0; Index < ARRAY_SIZE (mComplianceChecks); Index++) {
    CheckStatus = mComplianceChecks[Index] ();
    if (CheckStatus == EFI_SUCCESS) {
      Passed++;
    } else if (CheckStatus == EFI_NOT_FOUND) {
      Skipped++;
    } else if (CheckStatus == EFI_NOT_READY) {
      Inconclusive++;
    } else if (EFI_ERROR (CheckStatus)) {
      Failed++;
      if (!EFI_ERROR (Status)) {
        Status = CheckStatus;
      }
    } else {
      Inconclusive++;
      FfaComplianceTestLog (
        L"[INCONCLUSIVE] Check %u returned an unexpected warning: %r\n",
        Index + 1,
        CheckStatus
        );
    }
  }

  if (Failed != 0) {
    Result = L"FAIL";
  } else if (Inconclusive != 0) {
    Result = L"INCONCLUSIVE";
    Status = EFI_NOT_READY;
  } else if (Passed != 0) {
    Result = L"PASS";
  } else {
    Result = L"SKIP";
    Status = EFI_NOT_FOUND;
  }

  FfaComplianceTestLog (
    L"\nTests passed: %u; failed: %u; skipped: %u; inconclusive: %u\n",
    Passed,
    Failed,
    Skipped,
    Inconclusive
    );
  FfaComplianceTestLog (L"FFA_RESULT: %s\n", Result);
  return Status;
}

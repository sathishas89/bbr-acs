/** @file

  Header file for the EBBR FF-A compliance application.

  Copyright (c) 2026, Arm Ltd. All rights reserved.<BR>

  This program and the accompanying materials are licensed and made available
  under the terms and conditions of the BSD License which accompanies this
  distribution.  The full text of the license may be found at
  http://opensource.org/licenses/bsd-license.php

  THE PROGRAM IS DISTRIBUTED UNDER THE BSD LICENSE ON AN "AS IS" BASIS,
  WITHOUT WARRANTIES OR REPRESENTATIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED.

**/

#ifndef FFA_COMPLIANCE_TEST_H_
#define FFA_COMPLIANCE_TEST_H_

#include <Uefi.h>

/**
  Writes a formatted message to the UEFI console.

  @param[in] Format  The Unicode format string.
  @param[in] ...     The format arguments.
**/
VOID
FfaComplianceTestLog (
  IN CONST CHAR16  *Format,
  ...
  );

/**
  Checks the FF-A version at the Non-secure physical instance.

  @retval EFI_SUCCESS               A valid version >= 1.2 was returned.
  @retval EFI_NOT_READY             Compatibility could not be established.
  @retval EFI_INCOMPATIBLE_VERSION  The returned version is incompatible.
  @retval EFI_COMPROMISED_DATA      A version response is malformed.
**/
EFI_STATUS
EFIAPI
FfaComplianceTestVersionCheck (
  VOID
  );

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
  );

#endif // FFA_COMPLIANCE_TEST_H_

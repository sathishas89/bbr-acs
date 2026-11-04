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
  FfaComplianceTestVersionCheck.c

Abstract:
  Non-secure physical FF-A version compatibility check.

--*/

#include "FfaComplianceTest.h"

#include <IndustryStandard/ArmFfaSvc.h>
#include <Library/ArmSmcLib.h>
#include <Library/BaseMemoryLib.h>

#define FFA_REQUIRED_CALLER_VERSION  ARM_FFA_CREATE_VERSION (1, 2)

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
  )
{
  ARM_SMC_ARGS  Args;
  UINT32        Version;
  UINT16        MajorVersion;
  UINT16        MinorVersion;

  FfaComplianceTestLog (
    L"Checking platform firmware support for FF-A version 1.2 or later.\n"
    );

  //
  // The platform partner is responsible for FF-A initialization
  // and ensuring that the Non-secure physical FF-A instance
  // is accessible before executing this test.
  //
  ZeroMem (&Args, sizeof (Args));
  Args.Arg0 = ARM_FID_FFA_VERSION;
  Args.Arg1 = FFA_REQUIRED_CALLER_VERSION;
  ArmCallSmc (&Args);
  Version = (UINT32)Args.Arg0;

  if (Version == (UINT32)ARM_FFA_RET_NOT_SUPPORTED) {
    FfaComplianceTestLog (
      L"[INCONCLUSIVE] FFA001: Firmware could not confirm FF-A version support "
      L"(NOT_SUPPORTED).\n"
      );
    FfaComplianceTestLog (
      L"  FF-A may be unavailable, or version 1.2 may be unsupported "
      L"in the current boot state.\n"
      L"  Check FF-A support and initialization.\n"
      );
    return EFI_NOT_READY;
  }

  if (Version == (UINT32)ARM_FFA_RET_DENIED) {
    FfaComplianceTestLog (
      L"[INCONCLUSIVE] FFA001: Firmware rejected the FF-A version query "
      L"(DENIED).\n"
      );
    FfaComplianceTestLog (
      L"  The firmware returned an unexpected response to a version query.\n"
      );
    FfaComplianceTestLog (
      L"  Check FF-A initialization "
      L"and access from UEFI.\n"
      );
    return EFI_NOT_READY;
  }

  MajorVersion = ARM_FFA_MAJOR_VERSION_GET (Version);
  MinorVersion = ARM_FFA_MINOR_VERSION_GET (Version);

  if (((Version & BIT31) != 0) || (MajorVersion == 0)) {
    FfaComplianceTestLog (
      L"[FAIL] FFA001: Firmware returned an invalid FF-A version value: "
      L"0x%08x.\n",
      Version
      );
    FfaComplianceTestLog (
      L"  Check the FF-A version response.\n"
      );
    return EFI_COMPROMISED_DATA;
  }

  FfaComplianceTestLog (
    L"  Minimum FF-A version required: %u.%u; firmware reported: %u.%u "
    L"(raw response: 0x%08x).\n",
    ARM_FFA_MAJOR_VERSION_GET (FFA_REQUIRED_CALLER_VERSION),
    ARM_FFA_MINOR_VERSION_GET (FFA_REQUIRED_CALLER_VERSION),
    MajorVersion,
    MinorVersion,
    Version
    );
  //
  // Provisional policy: accept valid versions >= 1.2, pending confirmation
  // of major-version handling. FF-A DEN0077A v1.2 section 13.2.1 defines
  // compatibility more strictly, requiring matching major versions.
  //
  if (Version < FFA_REQUIRED_CALLER_VERSION) {
    FfaComplianceTestLog (
      L"[FAIL] FFA001: The reported FF-A version is older than "
      L"the required version 1.2.\n"
      );
    FfaComplianceTestLog (
      L"  Check FF-A version support "
      L"and platform configuration.\n"
      );
    return EFI_INCOMPATIBLE_VERSION;
  }

  FfaComplianceTestLog (
    L"[PASS] FFA001: The reported FF-A version meets "
    L"the minimum requirement of 1.2.\n"
    );
  return EFI_SUCCESS;
}

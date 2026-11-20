#pragma once

// Resource IDs the launcher's code uses. The resources themselves (dialog templates, bitmaps)
// are in the original exe and are not part of the sources.

// Dialogs
#define IDD_SILKROAD_DIALOG             102     // CBSClientDlg (modeless main window)
#define IDD_AGREEMENT                   197     // CAgreement

// CAgreement controls
#define IDC_AGREEMENT_TEXT              1024    // the text of config\agreement.txt (DDX_Text)
#define IDC_AGREE                       1027    // must be checked for the launcher to start
#define IDC_DISAGREE                    1028

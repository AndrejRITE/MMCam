#pragma once
#ifndef HELP_LAUNCHER_H
#define HELP_LAUNCHER_H

/*
	Opens the MMCam user guide (a static web site) in the default browser.

	Installed builds have it in "Help\index.html" next to MMCam.exe. Development builds
	fall back to the copy in the source tree (MMCam\src\Help), found relative to the
	executable (bin\x64\<Configuration>\) or to the working directory.

	A topic is the id of a section or heading in index.html, e.g. "camera-test".
	Windows drops the "#topic" part when it opens a file:// URL through the shell, so a
	topic is opened through a tiny redirect page written to the temp folder.
*/

#include <wx/wx.h>
#include <wx/file.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/utils.h>

namespace HelpLauncher
{
	/// Full path of Help\index.html, or empty if the help is not installed
	inline auto FindIndex() -> wxString
	{
		const wxFileName exe(wxStandardPaths::Get().GetExecutablePath());
		const wxString exeDir = exe.GetPath();
		const wxString candidates[] =
		{
			exeDir + "\\Help\\index.html",                                // installed
			wxGetCwd() + "\\Help\\index.html",                            // started from the install folder
			exeDir + "\\..\\..\\..\\MMCam\\src\\Help\\index.html",        // bin\x64\<Config>\ in the repository
			wxGetCwd() + "\\src\\Help\\index.html",                       // started from the project folder (Visual Studio)
		};
		for (const auto& c : candidates)
		{
			wxFileName f(c);
			f.Normalize(wxPATH_NORM_DOTS | wxPATH_NORM_ABSOLUTE);
			if (f.FileExists()) return f.GetFullPath();
		}
		return {};
	}

	inline auto IsAvailable() -> bool { return !FindIndex().empty(); }

	/// Opens the guide, optionally at a topic. Returns false (after telling the user) if it is missing.
	inline auto Open(const wxString& topic = wxEmptyString, wxWindow* parent = nullptr) -> bool
	{
		const wxString index = FindIndex();
		if (index.empty())
		{
			wxMessageBox("The MMCam help was not found.\n\nIt is installed in the \"Help\" folder next to MMCam.exe; "
				"reinstalling MMCam restores it.", "MMCam Help", wxICON_WARNING | wxOK, parent);
			return false;
		}

		const wxString url = wxFileName::FileNameToURL(wxFileName(index));
		if (topic.empty())
			return wxLaunchDefaultBrowser(url);

		const wxString target = url + "#" + topic;
		const wxString redirect = wxFileName(wxStandardPaths::Get().GetTempDir(), "mmcam_help_redirect.html").GetFullPath();
		wxFile file;
		if (file.Create(redirect, true) && file.Write(
			"<!doctype html><meta charset=\"utf-8\"><title>MMCam Help</title>"
			"<meta http-equiv=\"refresh\" content=\"0;url=" + target + "\">"
			"<script>location.replace(\"" + target + "\");</script>"))
		{
			file.Close();
			return wxLaunchDefaultBrowser(wxFileName::FileNameToURL(wxFileName(redirect)));
		}
		return wxLaunchDefaultBrowser(url);
	}
}

#endif // !HELP_LAUNCHER_H

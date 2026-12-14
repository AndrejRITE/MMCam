#pragma once
#ifndef REPORT_GENERATOR_UTILS_H
#define REPORT_GENERATOR_UTILS_H

// Small helpers for the PDF report (Generate Report): Unicode-safe image
// loading, running the Python and LaTeX tools without console windows, and
// making user text safe for LaTeX.

#include "wx/wx.h"
#include "wx/file.h"
#include "wx/filename.h"
#include "wx/textfile.h"
#include "wx/utils.h"

#include <opencv2/opencv.hpp>

#include <algorithm>
#include <cwctype>
#include <vector>

namespace ReportUtils
{
	// cv::imread takes a narrow path, so a folder with characters outside the
	// Windows code page (Czech letters on an English system, for example)
	// cannot be opened. Read the bytes with wx (wide path) and decode them.
	inline auto ReadImage(const wxString& path, int flags = cv::IMREAD_UNCHANGED) -> cv::Mat
	{
		if (path.IsEmpty() || !wxFileExists(path)) return {};

		wxFile file(path, wxFile::read);
		if (!file.IsOpened()) return {};

		const auto length = file.Length();
		if (length <= 0) return {};

		std::vector<unsigned char> buffer(static_cast<size_t>(length));
		if (file.Read(buffer.data(), buffer.size()) != static_cast<ssize_t>(buffer.size())) return {};

		try
		{
			return cv::imdecode(buffer, flags);
		}
		catch (const cv::Exception&)
		{
			return {};
		}
	}

	// Escape text typed by the user so it can be placed in the LaTeX source.
	// Without this a name such as "R&D" or "50%" breaks the whole PDF.
	inline auto EscapeLatex(const wxString& text) -> wxString
	{
		wxString out;
		out.reserve(text.length() + 8);
		for (const auto ch : text)
		{
			switch (static_cast<wxChar>(ch))
			{
			case '\\': out += "\\textbackslash{}"; break;
			case '&':  out += "\\&"; break;
			case '%':  out += "\\%"; break;
			case '$':  out += "\\$"; break;
			case '#':  out += "\\#"; break;
			case '_':  out += "\\_"; break;
			case '{':  out += "\\{"; break;
			case '}':  out += "\\}"; break;
			case '~':  out += "\\textasciitilde{}"; break;
			case '^':  out += "\\textasciicircum{}"; break;
			case '\r': break;
			case '\n': out += ' '; break;
			default:   out += ch; break;
			}
		}
		return out;
	}

	struct ProcessResult
	{
		long exitCode{ -1 };
		wxArrayString output{};
		wxArrayString errors{};

		auto Succeeded() const -> bool { return exitCode == 0; }

		// The last lines of the tool's messages, for an error dialog.
		auto Tail(size_t maxLines = 15) const -> wxString
		{
			wxArrayString all = errors;
			if (all.IsEmpty()) all = output;

			wxString text;
			const size_t first = all.GetCount() > maxLines ? all.GetCount() - maxLines : 0;
			if (first > 0) text << "...\n";
			for (size_t i = first; i < all.GetCount(); ++i)
				text << all[i] << "\n";
			return text;
		}
	};

	// Run a command without a console window and collect what it printed.
	// The event loop keeps running, so a progress dialog stays responsive.
	inline auto Run(const wxString& command, const wxString& workingDirectory = wxEmptyString) -> ProcessResult
	{
		ProcessResult result{};

		wxExecuteEnv env{};
		wxGetEnvMap(&env.env);
		// Python must read and print UTF-8 whatever the Windows code page is
		env.env["PYTHONUTF8"] = "1";
		env.env["PYTHONIOENCODING"] = "utf-8";
		if (!workingDirectory.IsEmpty()) env.cwd = workingDirectory;

		wxLogNull noLog; // wxExecute logs its own error if the program is missing
		result.exitCode = wxExecute
		(
			command,
			result.output,
			result.errors,
			wxEXEC_SYNC | wxEXEC_HIDE_CONSOLE | wxEXEC_NODISABLE,
			&env
		);
		return result;
	}

	inline auto Quote(const wxString& path) -> wxString
	{
		return "\"" + path + "\"";
	}

	// The lines of a pdflatex log that describe the first error:
	// "! Undefined control sequence." and the source line it points at.
	inline auto LatexErrorFromLog(const wxString& logPath, size_t maxLines = 8) -> wxString
	{
		wxTextFile log;
		if (!wxFileExists(logPath) || !log.Open(logPath, wxConvISO8859_1)) return {};

		wxString text;
		size_t taken{};
		bool inError{};
		for (size_t i = 0; i < log.GetLineCount() && taken < maxLines; ++i)
		{
			const auto& line = log[i];
			if (line.StartsWith("!") || (line.Contains(".tex:") && line.Contains(": ")))
				inError = true;
			if (!inError) continue;
			if (line.IsEmpty() && taken > 1) break;
			text << line << "\n";
			++taken;
		}
		return text;
	}

	// Sort file paths by file name, comparing runs of digits as numbers, so
	// "img_2" comes before "img_10". The file dialog returns a multiple
	// selection in click order, which is not the order of the focus positions.
	inline auto SortNaturally(wxArrayString& paths) -> void
	{
		auto compare = [](const wxString& aPath, const wxString& bPath) -> bool
			{
				const auto a = wxFileName(aPath).GetFullName().Lower();
				const auto b = wxFileName(bPath).GetFullName().Lower();
				size_t i{}, j{};
				while (i < a.length() && j < b.length())
				{
					const auto ca = static_cast<wchar_t>(a[i].GetValue());
					const auto cb = static_cast<wchar_t>(b[j].GetValue());
					if (std::iswdigit(ca) && std::iswdigit(cb))
					{
						size_t ei = i, ej = j;
						while (ei < a.length() && std::iswdigit(static_cast<wchar_t>(a[ei].GetValue()))) ++ei;
						while (ej < b.length() && std::iswdigit(static_cast<wchar_t>(b[ej].GetValue()))) ++ej;
						auto na = a.Mid(i, ei - i), nb = b.Mid(j, ej - j);
						// Compare as numbers: strip leading zeros, then by length, then by digits
						auto strip = [](wxString s) { while (s.length() > 1 && s[0] == '0') s.Remove(0, 1); return s; };
						na = strip(na); nb = strip(nb);
						if (na.length() != nb.length()) return na.length() < nb.length();
						if (na != nb) return na < nb;
						i = ei; j = ej;
						continue;
					}
					if (ca != cb) return ca < cb;
					++i; ++j;
				}
				return a.length() - i < b.length() - j;
			};

		std::vector<wxString> sorted(paths.begin(), paths.end());
		std::stable_sort(sorted.begin(), sorted.end(), compare);
		paths.Clear();
		for (const auto& p : sorted) paths.Add(p);
	}
}

#endif // !REPORT_GENERATOR_UTILS_H

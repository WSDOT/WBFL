#pragma once

#include <vector>
#include <string>

namespace GraphingUnitTests
{
	/// Records what is drawn into its device context so the tests can check the lines, curves, and text.
	/// The drawing is recorded in a Windows enhanced metafile, so the coordinates are exactly those given to Windows.
	class DrawingRecorder
	{
	public:
		struct Line { POINT start; POINT end; };
		struct Text { std::wstring text; POINT location; UINT align; };

		DrawingRecorder() { m_hDC = ::CreateEnhMetaFile(nullptr, nullptr, nullptr, nullptr); }
		~DrawingRecorder() { Finish(); }
		DrawingRecorder(const DrawingRecorder&) = delete;
		DrawingRecorder& operator=(const DrawingRecorder&) = delete;

		operator HDC() const { return m_hDC; }

		const std::vector<Line>& Lines() { Finish(); return m_Lines; }
		const std::vector<std::vector<POINT>>& Curves() { Finish(); return m_Curves; }
		const std::vector<Text>& Texts() { Finish(); return m_Texts; }
		size_t RectangleCount() { Finish(); return m_nRectangles; }

		/// Returns the text with this content, or nullptr if it wasn't drawn
		const Text* FindText(const std::wstring& text)
		{
			for (const auto& t : Texts())
			{
				if (t.text == text) return &t;
			}
			return nullptr;
		}

		/// Returns the text with this content. The test fails, and lists the text that was drawn, if it wasn't drawn
		const Text& GetText(const std::wstring& text)
		{
			auto pText = FindText(text);
			if (pText == nullptr)
			{
				std::wstring message(L"\"" + text + L"\" wasn't drawn. This was:");
				for (const auto& t : Texts()) message += L" \"" + t.text + L"\"";
				Microsoft::VisualStudio::CppUnitTestFramework::Assert::Fail(message.c_str());
			}
			return *pText;
		}

	private:
		HDC m_hDC = nullptr;
		POINT m_Position{ 0,0 };
		UINT m_Align = 0;
		std::vector<Line> m_Lines;
		std::vector<std::vector<POINT>> m_Curves;
		std::vector<Text> m_Texts;
		size_t m_nRectangles = 0;

		void Finish()
		{
			if (m_hDC == nullptr) return;
			HENHMETAFILE hMetafile = ::CloseEnhMetaFile(m_hDC);
			m_hDC = nullptr;
			::EnumEnhMetaFile(nullptr, hMetafile, &DrawingRecorder::OnRecord, this, nullptr);
			::DeleteEnhMetaFile(hMetafile);
		}

		static int CALLBACK OnRecord(HDC, HANDLETABLE*, const ENHMETARECORD* pRecord, int, LPARAM param)
		{
			auto& me = *reinterpret_cast<DrawingRecorder*>(param);
			switch (pRecord->iType)
			{
			case EMR_MOVETOEX:
				me.m_Position = { reinterpret_cast<const EMRMOVETOEX*>(pRecord)->ptl.x, reinterpret_cast<const EMRMOVETOEX*>(pRecord)->ptl.y };
				break;

			case EMR_LINETO:
			{
				POINT end{ reinterpret_cast<const EMRLINETO*>(pRecord)->ptl.x, reinterpret_cast<const EMRLINETO*>(pRecord)->ptl.y };
				me.m_Lines.push_back({ me.m_Position, end });
				me.m_Position = end;
				break;
			}

			case EMR_POLYLINE:
			{
				auto p = reinterpret_cast<const EMRPOLYLINE*>(pRecord);
				std::vector<POINT> points;
				for (DWORD i = 0; i < p->cptl; i++) points.push_back({ p->aptl[i].x, p->aptl[i].y });
				me.m_Curves.push_back(points);
				break;
			}

			case EMR_POLYLINE16:
			{
				auto p = reinterpret_cast<const EMRPOLYLINE16*>(pRecord);
				std::vector<POINT> points;
				for (DWORD i = 0; i < p->cpts; i++) points.push_back({ p->apts[i].x, p->apts[i].y });
				me.m_Curves.push_back(points);
				break;
			}

			case EMR_RECTANGLE:
				me.m_nRectangles++;
				break;

			case EMR_SETTEXTALIGN:
				me.m_Align = reinterpret_cast<const EMRSETTEXTALIGN*>(pRecord)->iMode;
				break;

			case EMR_EXTTEXTOUTW:
			{
				auto p = reinterpret_cast<const EMREXTTEXTOUTW*>(pRecord);
				if (0 < p->emrtext.nChars)
				{
					auto pText = reinterpret_cast<const wchar_t*>(reinterpret_cast<const BYTE*>(pRecord) + p->emrtext.offString);
					me.m_Texts.push_back({ std::wstring(pText, p->emrtext.nChars), { p->emrtext.ptlReference.x, p->emrtext.ptlReference.y }, me.m_Align });
				}
				break;
			}
			}
			return 1; // continue
		}
	};
}

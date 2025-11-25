#include "wtaPolygon.hpp"

constexpr auto MARGIN(20);

LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
	const WNDCLASSEXW wc
	{
		.cbSize{sizeof(WNDCLASSEXW)},
		.style{CS_HREDRAW | CS_VREDRAW},
		.lpfnWndProc{WindowProc},
		.cbClsExtra{},
		.cbWndExtra{},
		.hInstance{hInstance},
		.hIcon{LoadIconW(nullptr, IDI_APPLICATION)},
		.hCursor{LoadCursorW(nullptr, IDC_ARROW)},
		.hbrBackground{static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))},
		.lpszMenuName{nullptr},
		.lpszClassName{L"MooreCurveClass"},
		.hIconSm{}
	};

	if(!RegisterClassExW(&wc))
	{
		return EXIT_FAILURE;
	}

	auto hwnd(CreateWindowExW(0, wc.lpszClassName, L"Moore Curve", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, hInstance, nullptr));

	if(!hwnd)
	{
		return EXIT_FAILURE;
	}

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	MSG msg{};

	while(GetMessageW(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return static_cast<int>(msg.wParam);
}

void DrawForward(wta::Point_t& pos, wta::Polygon_t& path, double dir)
{
	constexpr auto step(10.);
	pos.addx(std::cos(dir) * step);
	pos.suby(std::sin(dir) * step);
	path.push_back(pos);
};

void Hilbert(UINT level, bool left, wta::Point_t& pos, wta::Polygon_t& path, double dir)
{
	if(!level)
	{
		return;
	}

	constexpr auto halfpi(std::numbers::pi / 2.);

	if(left)
	{
		dir += halfpi;
		Hilbert(level - 1, false, pos, path, dir);
		DrawForward(pos, path, dir);
		dir -= halfpi;
		Hilbert(level - 1, true, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, true, pos, path, dir);
		dir -= halfpi;
		DrawForward(pos, path, dir);
		Hilbert(level - 1, false, pos, path, dir);
	}
	else
	{
		dir -= halfpi;
		Hilbert(level - 1, true, pos, path, dir);
		DrawForward(pos, path, dir);
		dir += halfpi;
		Hilbert(level - 1, false, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, false, pos, path, dir);
		dir += halfpi;
		DrawForward(pos, path, dir);
		Hilbert(level - 1, true, pos, path, dir);
	}
}

void Moore(UINT level, bool left, wta::Point_t& pos, wta::Polygon_t& path, double dir)
{
	if(!level)
	{
		return;
	}

	if(left)
	{
		Hilbert(level - 1, true, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, false, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, false, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, true, pos, path, dir);
	}
	else
	{
		Hilbert(level - 1, false, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, true, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, true, pos, path, dir);
		DrawForward(pos, path, dir);
		Hilbert(level - 1, false, pos, path, dir);
	}
}

void DrawMoore(HDC hdc, const RECT& rc, UINT level)
{
	wta::Polygon_t path(1, {});
	wta::Point_t pos;
	double dir{};

	Moore(level, true, pos, path, dir);

	auto pmin(path.front());
	auto pmax(path.front());

	for(const auto& pt : path)
	{
		pmin.setx(std::min(pmin.getx(), pt.getx()));
		pmin.sety(std::min(pmin.gety(), pt.gety()));
		pmax.setx(std::max(pmax.getx(), pt.getx()));
		pmax.sety(std::max(pmax.gety(), pt.gety()));
	}

	const wta::iPoint_t LeftTop(rc.left, rc.top);
	const wta::iPoint_t RightBottom(rc.right, rc.bottom);
	const auto dimensions(RightBottom - LeftTop);
	const auto curve(pmax - pmin);
	const auto client(dimensions - 2 * MARGIN);
	const wta::Point_t fclient(client);
	const auto clientCurve(fclient / curve);
	const auto scale(clientCurve.min());
	const auto fdraw(curve * scale);
	const auto draw(fdraw.getiPoint());
	auto offset(dimensions - draw);
	offset /= 2;

	for(auto& rp : path)
	{
		auto pt(rp - pmin);
		pt *= scale;
		pt += offset;
		pt += LeftTop;
		rp = pt;
	}

	auto pen(CreatePen(PS_SOLID, 1, wta::WHITE));
	auto oldPen(SelectObject(hdc, pen));

	for(std::size_t i{}; i + 1 < path.size(); ++i)
	{
		const auto p1(path[i].getiPoint());
		const auto p2(path[i + 1].getiPoint());
		MoveToEx(hdc, p1.getx(), p1.gety(), nullptr);
		LineTo(hdc, p2.getx(), p2.gety());
	}

	SelectObject(hdc, oldPen);
	DeleteObject(pen);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	constexpr auto level(4u);
	LRESULT ret{};
	static RECT rc{};

	switch(msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:
		if(wParam == VK_ESCAPE)
		{
			PostMessageW(hwnd, WM_CLOSE, wParam, lParam);
		}
		break;

	case WM_PAINT:
	{
		PAINTSTRUCT ps{};
		auto hdc(BeginPaint(hwnd, &ps));

		DrawMoore(hdc, rc, level);

		EndPaint(hwnd, &ps);
		break;
	}

	case WM_SIZE:
		GetClientRect(hwnd, &rc);
		InvalidateRect(hwnd, nullptr, TRUE);
		break;

	default:
		ret = DefWindowProcW(hwnd, msg, wParam, lParam);
	}

	return ret;
}

#include <windows.h>
#include <string>
#include <vtkAutoInit.h>
VTK_MODULE_INIT(vtkRenderingOpenGL2);
VTK_MODULE_INIT(vtkInteractionStyle);
// VTK Includes
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkSmartPointer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkRendererCollection.h>
#include <vtkSphereSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkNamedColors.h>

// Глобальные переменные для VTK (в реальном проекте обернем в класс)
vtkSmartPointer<vtkRenderWindow> g_renderWindow;
vtkSmartPointer<vtkRenderer> g_renderer;

// Константы для компоновки
const int LEFT_PANEL_WIDTH = 300;

//_forward declarations_
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void InitVTKScene(HWND hWnd, int width, int height);
void ResizeVTKWindow(int width, int height);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "DefectScan3D_Class";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Не удалось зарегистрировать класс окна", "Ошибка", MB_ICONERROR);
        return 0;
    }

    HWND hWnd = CreateWindowEx(
        0, "DefectScan3D_Class", "ДефектСкан-3D :: Экспресс-контроль геометрии",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
        NULL, NULL, hInstance, NULL
    );

    if (!hWnd) return 0;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
    {
        // Инициализация VTK после создания главного окна
        RECT rc;
        GetClientRect(hWnd, &rc);
        int vtkWidth = rc.right - LEFT_PANEL_WIDTH;
        int vtkHeight = rc.bottom;

        InitVTKScene(hWnd, vtkWidth, vtkHeight);

        // Здесь позже мы добавим создание кнопок WinAPI для левой панели (CreateWindowEx для BUTTON, EDIT и т.д.)
        return 0;
    }
    case WM_SIZE:
    {
        // Пересчет размеров при изменении окна
        int newWidth = LOWORD(lParam);
        int newHeight = HIWORD(lParam);
        ResizeVTKWindow(newWidth - LEFT_PANEL_WIDTH, newHeight);
        return 0;
    }
    case WM_PAINT:
    {
        // Отрисовка фона для левой панели (чтобы визуально отделить её)
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rcLeft = { 0, 0, LEFT_PANEL_WIDTH, ps.rcPaint.bottom };
        HBRUSH hBrush = CreateSolidBrush(RGB(240, 240, 240));
        FillRect(hdc, &rcLeft, hBrush);
        DeleteObject(hBrush);

        // Рисуем разделительную линию
        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(180, 180, 180));
        SelectObject(hdc, hPen);
        MoveToEx(hdc, LEFT_PANEL_WIDTH, 0, NULL);
        LineTo(hdc, LEFT_PANEL_WIDTH, ps.rcPaint.bottom);
        DeleteObject(hPen);

        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_DESTROY:
    {
        // Очистка ресурсов VTK
        if (g_renderWindow) g_renderWindow->Finalize();
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

void InitVTKScene(HWND parentHwnd, int width, int height) {
    // 1. Создаем Renderer и RenderWindow
    g_renderer = vtkSmartPointer<vtkRenderer>::New();
    g_renderWindow = vtkSmartPointer<vtkRenderWindow>::New();

    // 2. ГЛАВНЫЙ ТРЮК: Встраиваем VTK в WinAPI окно
    g_renderWindow->SetParentId(parentHwnd);

    // Позиционируем VTK окно справа от левой панели
    g_renderWindow->SetPosition(LEFT_PANEL_WIDTH, 0);
    g_renderWindow->SetSize(width, height);
    g_renderWindow->SetWindowName("VTK Embedded View");

    // Отключаем стандартное интерактивное меню VTK (оно нам не нужно, будем делать свое)
    g_renderWindow->AddRenderer(g_renderer);
    g_renderer->SetBackground(0.2, 0.2, 0.25);

    // Создаем и привязываем интерактор правильно:
    auto interactor = vtkSmartPointer<vtkRenderWindowInteractor>::New();
    interactor->SetRenderWindow(g_renderWindow);

    auto style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    interactor->SetInteractorStyle(style);
    interactor->Initialize();

    g_renderWindow->AddRenderer(g_renderer);
    g_renderer->SetBackground(0.2, 0.2, 0.25); // Темно-серый фон

    // 3. Добавляем тестовый объект (Сфера), чтобы доказать, что рендер работает
    auto sphereSource = vtkSmartPointer<vtkSphereSource>::New();
    sphereSource->SetRadius(50.0);
    sphereSource->SetThetaResolution(30);
    sphereSource->SetPhiResolution(30);

    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(sphereSource->GetOutputPort());

    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(0.8, 0.2, 0.2); // Красный цвет (как зона брака)
    actor->GetProperty()->SetInterpolationToPhong();

    g_renderer->AddActor(actor);
    g_renderer->ResetCamera();

    // 4. Первый рендер
    g_renderWindow->Render();
}

void ResizeVTKWindow(int width, int height) {
    if (g_renderWindow) {
        g_renderWindow->SetSize(width, height);
        g_renderWindow->Render(); // Перерисовка при ресайзе
    }
}
// CyberTrace GUI
// A raylib front end for the CyberTrace backend. Every record shown here is
// read from, and every change is sent to, the CyberTraceApp coordinator, which
// owns the manually implemented data structures (linked lists, queue, stack,
// binary search tree and adjacency-list graph).

#include "raylib.h"
#include "CyberTraceApp.h"

#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Window, pages and colours
// ---------------------------------------------------------------------------

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 800;

enum Page
{
    PAGE_DASHBOARD,
    PAGE_DEVICES,
    PAGE_INCIDENTS,
    PAGE_ALERTS,
    PAGE_HISTORY,
    PAGE_NETWORK
};

const Color BACKGROUND = {10, 16, 29, 255};
const Color SIDEBAR = {15, 24, 40, 255};
const Color HEADER = {17, 28, 46, 255};
const Color PANEL = {21, 34, 54, 255};
const Color PANEL_LIGHT = {28, 44, 68, 255};
const Color BORDER = {39, 55, 77, 255};
const Color CYBER_BLUE = {40, 130, 240, 255};
const Color TEXT_WHITE = {235, 242, 250, 255};
const Color TEXT_GREY = {190, 203, 220, 255};
const Color TEXT_DIM = {148, 164, 186, 255};
const Color CYBER_GREEN = {50, 205, 130, 255};
const Color ACCENT_RED = {230, 85, 95, 255};
const Color ACCENT_ORANGE = {235, 165, 65, 255};
const Color ACCENT_YELLOW = {230, 205, 85, 255};
const Color DISABLED = {45, 58, 78, 255};

// ---------------------------------------------------------------------------
// Fonts
// ---------------------------------------------------------------------------
// raylib's built-in font is a small pixel font. The interface uses a normal
// system font instead (Segoe UI on Windows, Arial as a fallback). Each size is
// rasterised once at its exact pixel size so text stays sharp. If no font file
// is found, raylib's built-in font is used.

// The interface is laid out on a fixed 1280 x 800 canvas and drawn scaled to
// fit the window, so it grows when the window is bigger or maximised.
static float g_uiScale = 1.0f;
static Vector2 g_uiOffset = {0.0f, 0.0f};

static std::string g_regularFontPath;
static std::string g_boldFontPath;
static std::map<int, Font> g_regularFonts;
static std::map<int, Font> g_boldFonts;

static std::string FirstExistingFile(const char* const* paths, int count)
{
    for (int i = 0; i < count; i++)
        if (FileExists(paths[i]))
            return paths[i];
    return "";
}

static void InitUIFonts()
{
    const char* regular[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    };
    const char* bold[] = {
        "C:/Windows/Fonts/seguisb.ttf",  // Segoe UI Semibold
        "C:/Windows/Fonts/segoeuib.ttf", // Segoe UI Bold
        "C:/Windows/Fonts/arialbd.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    };
    g_regularFontPath = FirstExistingFile(regular, 3);
    g_boldFontPath = FirstExistingFile(bold, 4);
    if (g_boldFontPath.empty())
        g_boldFontPath = g_regularFontPath;
}

static void UnloadUIFonts()
{
    for (auto& entry : g_regularFonts)
        UnloadFont(entry.second);
    for (auto& entry : g_boldFonts)
        UnloadFont(entry.second);
    g_regularFonts.clear();
    g_boldFonts.clear();
}

static bool HasUIFont()
{
    return !g_regularFontPath.empty();
}

static Font GetUIFont(int size, bool bold)
{
    if (!HasUIFont())
        return GetFontDefault();

    // Rasterise at the size the text really appears on screen, so it stays sharp.
    int pixelSize = (int)(size * g_uiScale + 0.5f);
    if (pixelSize < 6)
        pixelSize = 6;

    std::map<int, Font>& cache = bold ? g_boldFonts : g_regularFonts;
    auto found = cache.find(pixelSize);
    if (found != cache.end())
        return found->second;

    const std::string& path = bold ? g_boldFontPath : g_regularFontPath;
    Font font = LoadFontEx(path.c_str(), pixelSize, nullptr, 0);
    if (font.texture.id == 0)
        font = GetFontDefault();
    else
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    cache[pixelSize] = font;
    return font;
}

static float UISpacing(int size)
{
    // The built-in font needs extra spacing; a real font does not.
    return HasUIFont() ? 0.0f : size / 10.0f;
}

// Large text (headings, big numbers) uses the bold face.
static bool UseBold(int size)
{
    return size >= 20;
}

// A real font looks smaller than the pixel font at the same size, so all
// text is drawn larger: small labels gain 4 pixels, body text about 25%,
// and large headings about 15%.
static int UISize(int size)
{
    if (!HasUIFont())
        return size;
    if (size <= 13)
        return size + 4;
    if (size <= 18)
        return (int)(size * 1.25f + 0.5f);
    return (int)(size * 1.15f + 0.5f);
}

static int MeasureUIText(const char* text, int size)
{
    size = UISize(size);
    Font font = GetUIFont(size, UseBold(size));
    return (int)(MeasureTextEx(font, text, (float)size, UISpacing(size)).x + 0.5f);
}

static int MeasureUITextStyled(const char* text, int size, bool bold)
{
    size = UISize(size);
    Font font = GetUIFont(size, bold);
    return (int)(MeasureTextEx(font, text, (float)size, UISpacing(size)).x + 0.5f);
}

static void DrawUITextStyled(const char* text, int x, int y, int size, Color color, bool bold)
{
    size = UISize(size);
    Font font = GetUIFont(size, bold);
    DrawTextEx(font, text, {(float)x, (float)y}, (float)size, UISpacing(size), color);
}

static void DrawUIText(const char* text, int x, int y, int size, Color color)
{
    DrawUITextStyled(text, x, y, size, color, UseBold(size));
}

// ---------------------------------------------------------------------------
// Small UI toolkit
// ---------------------------------------------------------------------------

struct TextField
{
    char text[96];
    int capacity; // maximum characters + 1 (at most 96)
    bool numeric; // accept digits only
};

struct StatusMessage
{
    std::string text = "Ready.";
    Color color = TEXT_GREY;

    void ok(const std::string& value)
    {
        text = value;
        color = CYBER_GREEN;
    }

    void error(const std::string& value)
    {
        text = value;
        color = ACCENT_RED;
    }

    void info(const std::string& value)
    {
        text = value;
        color = TEXT_GREY;
    }
};

// The text field that currently receives typing (nullptr when none).
static TextField* g_activeField = nullptr;
// Set when a text field was clicked this frame.
static bool g_fieldClicked = false;
// Set when the mouse is over something clickable this frame.
static bool g_pointerCursor = false;

static bool IsHovered(Rectangle r)
{
    return CheckCollisionPointRec(GetMousePosition(), r);
}

static bool IsClicked(Rectangle r)
{
    return IsHovered(r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Shortens text with "..." so it fits in maxWidth pixels.
static std::string Fit(const std::string& text, int fontSize, int maxWidth)
{
    if (MeasureUIText(text.c_str(), fontSize) <= maxWidth)
        return text;

    std::string shortened = text;
    while (!shortened.empty() &&
           MeasureUIText((shortened + "...").c_str(), fontSize) > maxWidth)
    {
        shortened.pop_back();
    }
    return shortened + "...";
}

static void DrawFitText(const std::string& text, int x, int y, int fontSize,
                        int maxWidth, Color color)
{
    DrawUIText(Fit(text, fontSize, maxWidth).c_str(), x, y, fontSize, color);
}

// Draws a status message, wrapping it onto a second line when it is long.
static void DrawMessage(const StatusMessage& message, int x, int y, int maxWidth)
{
    const int size = 13;
    const std::string& text = message.text;
    if (MeasureUIText(text.c_str(), size) <= maxWidth)
    {
        DrawUIText(text.c_str(), x, y, size, message.color);
        return;
    }

    // Break at the last space that keeps the first line inside maxWidth.
    std::size_t split = std::string::npos;
    for (std::size_t i = 0; i < text.size(); i++)
    {
        if (text[i] == ' ' && MeasureUIText(text.substr(0, i).c_str(), size) <= maxWidth)
            split = i;
    }
    if (split == std::string::npos)
    {
        DrawFitText(text, x, y, size, maxWidth, message.color);
        return;
    }
    DrawUIText(text.substr(0, split).c_str(), x, y, size, message.color);
    DrawFitText(text.substr(split + 1), x, y + 18, size, maxWidth, message.color);
}

static void DrawPanel(Rectangle r, const char* title)
{
    DrawRectangleRounded(r, 0.03f, 8, PANEL);
    DrawRectangleRoundedLinesEx(r, 0.03f, 8, 1.0f, BORDER);
    if (title != nullptr)
        DrawUITextStyled(title, (int)r.x + 20, (int)r.y + 13, 16, TEXT_WHITE, true);
}

static bool DrawButton(Rectangle r, const char* text, Color color = CYBER_BLUE,
                       bool enabled = true)
{
    bool hover = enabled && IsHovered(r);
    if (hover)
        g_pointerCursor = true;

    Color fill = !enabled ? DISABLED : (hover ? ColorBrightness(color, 0.2f) : color);
    DrawRectangleRounded(r, 0.18f, 8, fill);

    int fontSize = 14;
    while (fontSize > 9 && MeasureUITextStyled(text, fontSize, true) > (int)r.width - 14)
        fontSize--;
    int textWidth = MeasureUITextStyled(text, fontSize, true);
    int textHeight = UISize(fontSize);
    DrawUITextStyled(text, (int)(r.x + (r.width - textWidth) / 2),
                     (int)(r.y + (r.height - textHeight) / 2), fontSize,
                     enabled ? WHITE : TEXT_DIM, true);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void HandleTyping(TextField& field)
{
    int key = GetCharPressed();
    while (key > 0)
    {
        int length = (int)std::strlen(field.text);
        bool allowed = field.numeric ? (key >= '0' && key <= '9')
                                     : (key >= 32 && key <= 126);
        if (allowed && length < field.capacity - 1)
        {
            field.text[length] = (char)key;
            field.text[length + 1] = '\0';
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
    {
        int length = (int)std::strlen(field.text);
        if (length > 0)
            field.text[length - 1] = '\0';
    }
}

static void DrawInput(const char* label, Rectangle r, TextField& field)
{
    DrawUIText(label, (int)r.x, (int)r.y - UISize(13) - 4, 13, TEXT_GREY);

    if (IsHovered(r))
        g_pointerCursor = true;
    if (IsClicked(r))
    {
        g_activeField = &field;
        g_fieldClicked = true;
    }

    bool active = (g_activeField == &field);
    DrawRectangleRounded(r, 0.12f, 6, active ? Color{30, 51, 78, 255} : HEADER);
    DrawRectangleRoundedLinesEx(r, 0.12f, 6, 1.0f, active ? CYBER_BLUE : BORDER);

    // Show the end of long text so the caret stays visible.
    std::string shown = field.text;
    int maxWidth = (int)r.width - 24;
    while (!shown.empty() && MeasureUIText(shown.c_str(), 16) > maxWidth)
        shown.erase(0, 1);

    int textY = (int)(r.y + (r.height - UISize(16)) / 2);
    DrawUIText(shown.c_str(), (int)r.x + 10, textY, 16, TEXT_WHITE);

    if (active)
    {
        if (((int)(GetTime() * 2.0)) % 2 == 0)
        {
            int caretX = (int)r.x + 11 + MeasureUIText(shown.c_str(), 16);
            DrawRectangle(caretX, textY, 2, UISize(16), CYBER_BLUE);
        }
        HandleTyping(field);
    }
}

static void SetField(TextField& field, const std::string& value)
{
    std::snprintf(field.text, (size_t)field.capacity, "%s", value.c_str());
}

static void ClearField(TextField& field)
{
    field.text[0] = '\0';
}

// Colour used for status and severity words throughout the interface.
static Color WordColor(const std::string& word)
{
    std::string w;
    for (char c : word)
        w += (char)std::tolower((unsigned char)c);

    if (w == "critical" || w == "compromised" || w == "open")
        return ACCENT_RED;
    if (w == "high" || w == "isolated")
        return ACCENT_ORANGE;
    if (w == "medium" || w == "investigating")
        return ACCENT_YELLOW;
    if (w == "low" || w == "active" || w == "resolved" || w == "closed")
        return CYBER_GREEN;
    if (w == "inactive")
        return TEXT_GREY;
    return CYBER_BLUE;
}

// Draws a small coloured label and returns its width.
static int DrawTag(const std::string& text, int x, int y, int maxWidth = 120)
{
    Color color = WordColor(text);
    std::string shown = Fit(text, 12, maxWidth - 14);
    int width = MeasureUIText(shown.c_str(), 12) + 14;
    DrawRectangleRounded({(float)x, (float)y, (float)width, 20}, 0.5f, 6, Fade(color, 0.18f));
    DrawUIText(shown.c_str(), x + 7, y + (20 - UISize(12)) / 2, 12, color);
    return width;
}

// A row of selectable chips that writes the chosen option into a field.
static void DrawChoices(const char* label, float x, float y,
                        const char* const* options, int count, TextField& field)
{
    DrawUIText(label, (int)x, (int)y - UISize(13) - 4, 13, TEXT_GREY);

    float cx = x;
    for (int i = 0; i < count; i++)
    {
        int width = MeasureUIText(options[i], 13) + 16;
        Rectangle chip = {cx, y, (float)width, 30};
        bool selected = std::strcmp(field.text, options[i]) == 0;
        Color color = WordColor(options[i]);

        if (IsHovered(chip))
            g_pointerCursor = true;
        if (IsClicked(chip))
            SetField(field, options[i]);

        DrawRectangleRounded(chip, 0.4f, 6, selected ? Fade(color, 0.28f) : HEADER);
        DrawRectangleRoundedLinesEx(chip, 0.4f, 6, 1.0f, selected ? color : BORDER);
        DrawUIText(options[i], (int)cx + 8, (int)(y + (30 - UISize(13)) / 2), 13,
                   selected ? color : TEXT_GREY);
        cx += (float)width + 5;
    }
}

// Updates a scroll offset with the mouse wheel and returns it.
static int UpdateScroll(int& scroll, Rectangle area, int total, int visible)
{
    if (IsHovered(area))
        scroll -= (int)GetMouseWheelMove();

    int maxScroll = total > visible ? total - visible : 0;
    if (scroll > maxScroll)
        scroll = maxScroll;
    if (scroll < 0)
        scroll = 0;
    return scroll;
}

static void DrawScrollInfo(int x, int y, int scroll, int visible, int total)
{
    if (total <= visible)
        return;
    int last = scroll + visible < total ? scroll + visible : total;
    DrawUIText(TextFormat("Showing %d-%d of %d  (scroll for more)", scroll + 1, last, total),
             x, y, 12, TEXT_DIM);
}

// Reads a positive integer ID. Returns false for empty or invalid text.
static bool ParseId(const char* text, int& result)
{
    if (text[0] == '\0')
        return false;

    errno = 0;
    char* end = nullptr;
    long value = std::strtol(text, &end, 10);
    if (*end != '\0' || errno == ERANGE || value <= 0 || value > INT_MAX)
        return false;

    result = (int)value;
    return true;
}

static bool Succeeded(CyberTraceApp::Result result)
{
    return result != CyberTraceApp::Result::Rejected;
}

static std::string HistoryNote(CyberTraceApp::Result result)
{
    return result == CyberTraceApp::Result::SucceededWithoutHistory
               ? " (history entry could not be recorded)"
               : "";
}

static std::string JoinIds(const std::vector<int>& ids, const char* separator)
{
    std::string text;
    for (std::size_t i = 0; i < ids.size(); i++)
    {
        if (i > 0)
            text += separator;
        text += std::to_string(ids[i]);
    }
    return text;
}

// ---------------------------------------------------------------------------
// Application state
// ---------------------------------------------------------------------------

const char* const DEVICE_STATUSES[] = {"Active", "Inactive", "Compromised", "Isolated"};
const char* const SEVERITIES[] = {"Low", "Medium", "High", "Critical"};
const char* const INCIDENT_STATUSES[] = {"Open", "Investigating", "Resolved"};

struct GuiState
{
    CyberTraceApp app;
    Page page = PAGE_DASHBOARD;

    // Dashboard
    StatusMessage dashboardMessage;

    // Devices
    TextField deviceId{"", 10, true};
    TextField deviceName{"", 40, false};
    TextField deviceType{"", 30, false};
    TextField deviceIp{"", 40, false};
    TextField deviceStatus{"Active", 20, false};
    StatusMessage deviceMessage;
    int deviceScroll = 0;

    // Incidents
    TextField incidentId{"", 10, true};
    TextField incidentDevice{"", 10, true};
    TextField incidentType{"", 40, false};
    TextField incidentDescription{"", 80, false};
    TextField incidentSeverity{"Medium", 20, false};
    TextField incidentStatus{"Open", 20, false};
    StatusMessage incidentMessage;
    int incidentScroll = 0;

    TextField bstSearchId{"", 10, true};
    StatusMessage bstMessage;
    std::vector<int> traversal;      // IDs in the chosen traversal order
    double traversalStart = 0.0;     // time the traversal animation started
    int bstHighlightId = 0;          // ID found by the last BST search

    // Alerts
    TextField alertId{"", 10, true};
    TextField alertDevice{"", 10, true};
    TextField alertDescription{"", 80, false};
    TextField alertSeverity{"High", 20, false};
    StatusMessage alertMessage;
    int alertScroll = 0;
    bool hasProcessedAlert = false;
    Alert lastProcessedAlert{};

    // History
    StatusMessage historyMessage;
    int historyScroll = 0;

    // Network
    TextField networkFirst{"", 10, true};
    TextField networkSecond{"", 10, true};
    StatusMessage networkMessage;
    int adjacencyScroll = 0;
    int selectedDevice = 0;
};

// ---------------------------------------------------------------------------
// Demo data (lets the examiner see every structure populated in one click)
// ---------------------------------------------------------------------------

static bool LoadDemoData(CyberTraceApp& app)
{
    if (app.countDevices() != 0 || app.countIncidents() != 0 || app.countPendingAlerts() != 0)
        return false;

    const Device devices[] = {
        {101, "Core-Router", "Router", "10.0.0.1", "Active"},
        {102, "Edge-Firewall", "Firewall", "10.0.0.2", "Active"},
        {103, "Web-Server", "Server", "10.0.1.10", "Active"},
        {104, "DB-Server", "Server", "10.0.1.20", "Isolated"},
        {105, "HR-Laptop", "Workstation", "10.0.2.15", "Compromised"},
        {106, "Access-Switch", "Switch", "10.0.0.5", "Active"},
        {107, "Admin-PC", "Workstation", "10.0.2.30", "Inactive"},
    };
    for (const Device& device : devices)
        app.addDevice(device);

    const int links[][2] = {{101, 102}, {101, 106}, {102, 103}, {106, 103},
                            {106, 104}, {106, 105}, {106, 107}};
    for (const auto& link : links)
        app.addConnection(link[0], link[1]);

    // Inserted in this order the IDs form a balanced-looking BST.
    const Incident incidents[] = {
        {50, 105, "Malware", "Critical", "Ransomware detected on HR laptop", "Investigating"},
        {30, 103, "Phishing", "Medium", "Credential phishing page hosted", "Open"},
        {70, 104, "Data Breach", "High", "Unusual database export", "Investigating"},
        {20, 102, "Port Scan", "Low", "External scan blocked at firewall", "Resolved"},
        {40, 101, "Config Change", "Medium", "Unauthorised routing change", "Open"},
        {60, 103, "DDoS", "High", "Traffic spike on web server", "Resolved"},
        {80, 105, "Privilege Escalation", "Critical", "Local admin rights obtained", "Open"},
    };
    for (const Incident& incident : incidents)
        app.addIncident(incident);

    const Alert alerts[] = {
        {1, 105, "Suspicious PowerShell execution", "Critical"},
        {2, 103, "Multiple failed SSH logins", "High"},
        {3, 102, "Firewall rule modified", "Medium"},
        {4, 104, "Large outbound transfer", "High"},
        {5, 107, "Antivirus definitions outdated", "Low"},
    };
    for (const Alert& alert : alerts)
        app.addAlert(alert);

    return true;
}

// ---------------------------------------------------------------------------
// Shared page heading
// ---------------------------------------------------------------------------

static void DrawPageHeading(const char* title, const char* subtitle)
{
    DrawUIText(title, 280, 98, 28, TEXT_WHITE);
    DrawUIText(subtitle, 280, 134, 15, TEXT_GREY);
}

// ---------------------------------------------------------------------------
// Dashboard
// ---------------------------------------------------------------------------

static void DrawStatCard(Rectangle r, const char* heading, const std::string& value,
                         const char* note, Color accent)
{
    DrawRectangleRounded(r, 0.08f, 8, PANEL);
    DrawRectangleRoundedLinesEx(r, 0.08f, 8, 1.0f, BORDER);
    DrawRectangle((int)r.x, (int)r.y + 14, 4, (int)r.height - 28, accent);

    DrawUIText(heading, (int)r.x + 20, (int)r.y + 18, 13, TEXT_GREY);
    DrawUIText(value.c_str(), (int)r.x + 20, (int)r.y + 44, 36, TEXT_WHITE);
    DrawUIText(note, (int)r.x + 20, (int)r.y + 92, 12, TEXT_DIM);
}

static void DrawDashboard(GuiState& s)
{
    CyberTraceApp& app = s.app;
    DashboardCounts counts = app.getDashboardCounts();

    DrawPageHeading("Dashboard Overview", "Live statistics from the CyberTrace data structures.");

    const char* headings[] = {"TOTAL DEVICES", "TOTAL INCIDENTS", "PENDING ALERTS", "NETWORK LINKS"};
    const char* notes[] = {"Device linked list", "Incident list + BST", "Alert queue (FIFO)",
                           "Adjacency-list graph"};
    std::string values[] = {std::to_string(counts.devices), std::to_string(counts.incidents),
                            std::to_string(counts.pendingAlerts),
                            std::to_string(counts.connections)};
    Color accents[] = {CYBER_BLUE, ACCENT_ORANGE, ACCENT_RED, CYBER_GREEN};
    Page targets[] = {PAGE_DEVICES, PAGE_INCIDENTS, PAGE_ALERTS, PAGE_NETWORK};

    for (int i = 0; i < 4; i++)
    {
        Rectangle card = {280.0f + i * 246.0f, 172, 230, 120};
        DrawStatCard(card, headings[i], values[i], notes[i], accents[i]);
        if (IsHovered(card))
            g_pointerCursor = true;
        if (IsClicked(card))
            s.page = targets[i];
    }

    // Recent activity, newest first (getHistory already returns newest first).
    Rectangle activity = {280, 312, 600, 463};
    DrawPanel(activity, "RECENT INVESTIGATION ACTIVITY");
    DrawUIText("Newest first, read from the top of the history stack", 300, 354, 12, TEXT_DIM);

    std::vector<InvestigationActionSummary> history = app.getHistory();
    if (history.empty())
    {
        DrawUIText("No investigation activity yet.", 300, 388, 16, TEXT_GREY);
        DrawUIText("Add a device, or press LOAD DEMO DATA.", 300, 414, 14, TEXT_DIM);
    }
    else
    {
        int y = 378;
        for (std::size_t i = 0; i < history.size() && i < 8; i++)
        {
            const InvestigationActionSummary& action = history[i];
            DrawRectangleRounded({300, (float)y, 560, 38}, 0.2f, 6, PANEL_LIGHT);
            DrawUIText(TextFormat("#%d", action.actionId), 312, y + 12, 13, TEXT_DIM);
            int tagWidth = DrawTag(action.entityType, 360, y + 9);
            DrawFitText(action.description, 360 + tagWidth + 10, y + 12, 14,
                        480 - tagWidth, TEXT_WHITE);
            y += 44;
        }
        if (history.size() > 8)
            DrawUIText(TextFormat("+ %d older actions on the History page", (int)history.size() - 8),
                     300, y + 4, 12, TEXT_DIM);
    }

    // Status summary
    Rectangle status = {900, 312, 350, 463};
    DrawPanel(status, "SYSTEM STATUS");

    std::vector<Device> devices = app.getDevices();
    std::vector<Incident> incidents = app.getIncidents();
    int compromised = 0;
    for (const Device& device : devices)
        if (device.status == "Compromised")
            compromised++;
    int unresolved = 0;
    for (const Incident& incident : incidents)
        if (incident.status != "Resolved" && incident.status != "Closed")
            unresolved++;

    DrawUIText("Compromised devices", 920, 362, 14, TEXT_GREY);
    DrawUIText(std::to_string(compromised).c_str(), 1200, 358, 20,
             compromised > 0 ? ACCENT_RED : CYBER_GREEN);
    DrawUIText("Unresolved incidents", 920, 397, 14, TEXT_GREY);
    DrawUIText(std::to_string(unresolved).c_str(), 1200, 393, 20,
             unresolved > 0 ? ACCENT_ORANGE : CYBER_GREEN);
    DrawUIText("Actions in history", 920, 432, 14, TEXT_GREY);
    DrawUIText(std::to_string(app.countActions()).c_str(), 1200, 428, 20, TEXT_WHITE);

    DrawLine(920, 462, 1230, 462, BORDER);
    DrawUIText("NEXT ALERT IN QUEUE", 920, 478, 13, TEXT_GREY);

    Alert next{};
    if (app.peekNextAlert(next))
    {
        DrawRectangleRounded({920, 500, 310, 70}, 0.15f, 6, PANEL_LIGHT);
        DrawUIText(TextFormat("Alert #%d  -  Device %d", next.id, next.deviceId), 934, 512, 14,
                 TEXT_WHITE);
        DrawTag(next.severity, 1140, 509, 85);
        DrawFitText(next.description, 934, 542, 13, 285, TEXT_GREY);
    }
    else
    {
        DrawUIText("No pending alerts.", 920, 505, 14, TEXT_DIM);
    }

    DrawLine(920, 590, 1230, 590, BORDER);
    DrawUIText("SAMPLE DATA", 920, 606, 13, TEXT_GREY);
    DrawUIText("Fills every structure with example", 920, 628, 13, TEXT_DIM);
    DrawUIText("devices, incidents, alerts and links.", 920, 646, 13, TEXT_DIM);

    bool empty = counts.devices == 0 && counts.incidents == 0 && counts.pendingAlerts == 0;
    if (DrawButton({920, 676, 310, 40}, "LOAD DEMO DATA", CYBER_GREEN, empty))
    {
        if (LoadDemoData(app))
            s.dashboardMessage.ok("Demo data loaded into all data structures.");
        else
            s.dashboardMessage.error("Demo data needs an empty system.");
    }
    if (!empty && s.dashboardMessage.text == "Ready.")
        s.dashboardMessage.info("Demo data is only available on an empty system.");
    DrawMessage(s.dashboardMessage, 920, 728, 310);
}

// ---------------------------------------------------------------------------
// Devices (singly linked list + graph vertices)
// ---------------------------------------------------------------------------

static void ClearDeviceForm(GuiState& s)
{
    ClearField(s.deviceId);
    ClearField(s.deviceName);
    ClearField(s.deviceType);
    ClearField(s.deviceIp);
    SetField(s.deviceStatus, "Active");
}

static void LoadDeviceIntoForm(GuiState& s, const Device& device)
{
    SetField(s.deviceId, std::to_string(device.id));
    SetField(s.deviceName, device.name);
    SetField(s.deviceType, device.type);
    SetField(s.deviceIp, device.ipAddress);
    SetField(s.deviceStatus, device.status);
}

static bool ReadDeviceForm(GuiState& s, Device& device)
{
    if (!ParseId(s.deviceId.text, device.id))
    {
        s.deviceMessage.error("Enter a positive whole number for the device ID.");
        return false;
    }
    if (s.deviceName.text[0] == '\0' || s.deviceType.text[0] == '\0' ||
        s.deviceIp.text[0] == '\0' || s.deviceStatus.text[0] == '\0')
    {
        s.deviceMessage.error("Fill in the name, type, IP address and status.");
        return false;
    }
    device.name = s.deviceName.text;
    device.type = s.deviceType.text;
    device.ipAddress = s.deviceIp.text;
    device.status = s.deviceStatus.text;
    return true;
}

static void DrawDevicesPage(GuiState& s)
{
    CyberTraceApp& app = s.app;
    DrawPageHeading("Device Management", "Add, search, update and delete network devices (singly linked list).");

    Rectangle form = {280, 172, 360, 603};
    DrawPanel(form, "DEVICE DETAILS");

    DrawInput("Device ID", {300, 232, 320, 36}, s.deviceId);
    DrawInput("Device Name", {300, 294, 320, 36}, s.deviceName);
    DrawInput("Device Type (e.g. Router, Server)", {300, 356, 320, 36}, s.deviceType);
    DrawInput("IP Address", {300, 418, 320, 36}, s.deviceIp);
    DrawChoices("Status", 300, 480, DEVICE_STATUSES, 4, s.deviceStatus);

    if (DrawButton({300, 535, 155, 40}, "ADD DEVICE", CYBER_GREEN))
    {
        Device device;
        if (ReadDeviceForm(s, device))
        {
            CyberTraceApp::Result result = app.addDevice(device);
            if (Succeeded(result))
            {
                s.deviceMessage.ok("Device " + std::to_string(device.id) + " added." +
                                   HistoryNote(result));
                ClearDeviceForm(s);
            }
            else
            {
                s.deviceMessage.error("Device ID " + std::to_string(device.id) + " already exists.");
            }
        }
    }

    if (DrawButton({465, 535, 155, 40}, "SEARCH"))
    {
        int id = 0;
        Device found;
        if (!ParseId(s.deviceId.text, id))
            s.deviceMessage.error("Type a device ID to search for.");
        else if (app.searchDevice(id, found))
        {
            LoadDeviceIntoForm(s, found);
            s.deviceMessage.ok("Device " + std::to_string(id) + " found. Details loaded.");
        }
        else
            s.deviceMessage.error("No device with ID " + std::to_string(id) + ".");
    }

    if (DrawButton({300, 585, 155, 40}, "UPDATE", ACCENT_ORANGE))
    {
        Device device;
        Device existing;
        if (ReadDeviceForm(s, device))
        {
            if (!app.searchDevice(device.id, existing))
                s.deviceMessage.error("No device with ID " + std::to_string(device.id) + ".");
            else
            {
                CyberTraceApp::Result result = app.updateDevice(device);
                if (Succeeded(result))
                    s.deviceMessage.ok("Device " + std::to_string(device.id) +
                                       " updated. You can undo this on the History page." +
                                       HistoryNote(result));
                else
                    s.deviceMessage.error("Update failed.");
            }
        }
    }

    if (DrawButton({465, 585, 155, 40}, "DELETE", ACCENT_RED))
    {
        int id = 0;
        Device existing;
        if (!ParseId(s.deviceId.text, id))
            s.deviceMessage.error("Type the ID of the device to delete.");
        else if (!app.searchDevice(id, existing))
            s.deviceMessage.error("No device with ID " + std::to_string(id) + ".");
        else
        {
            CyberTraceApp::Result result = app.deleteDevice(id);
            if (Succeeded(result))
            {
                s.deviceMessage.ok("Device " + std::to_string(id) + " and its links deleted." +
                                   HistoryNote(result));
                ClearDeviceForm(s);
                if (s.selectedDevice == id)
                    s.selectedDevice = 0;
            }
            else
                s.deviceMessage.error("Device " + std::to_string(id) +
                                      " is used by an incident. Delete that incident first.");
        }
    }

    if (DrawButton({300, 635, 320, 34}, "CLEAR FORM", PANEL_LIGHT))
    {
        ClearDeviceForm(s);
        s.deviceMessage.info("Form cleared.");
    }

    DrawMessage(s.deviceMessage, 300, 684, 320);
    DrawUIText("Tip: click a row in the table to load it.", 300, 745, 12, TEXT_DIM);

    // Device table
    Rectangle list = {660, 172, 590, 603};
    DrawPanel(list, "REGISTERED DEVICES");
    DrawUIText(TextFormat("%d in list", (int)app.countDevices()), 1160, 192, 13, TEXT_GREY);

    const int columns[] = {680, 728, 862, 965, 1072, 1124};
    const char* headers[] = {"ID", "NAME", "TYPE", "IP ADDRESS", "LINKS", "STATUS"};
    for (int i = 0; i < 6; i++)
        DrawUIText(headers[i], columns[i], 226, 12, TEXT_GREY);
    DrawLine(680, 246, 1230, 246, BORDER);

    std::vector<Device> devices = app.getDevices();
    const int rowHeight = 36;
    const int visible = 13;
    Rectangle tableArea = {660, 250, 590, (float)(visible * rowHeight)};
    int scroll = UpdateScroll(s.deviceScroll, tableArea, (int)devices.size(), visible);

    if (devices.empty())
        DrawUIText("No devices registered yet.", 680, 262, 15, TEXT_GREY);

    int y = 252;
    for (int i = scroll; i < (int)devices.size() && i < scroll + visible; i++)
    {
        const Device& device = devices[i];
        Rectangle row = {672, (float)y, 566, (float)rowHeight - 4};
        if (IsHovered(row))
        {
            DrawRectangleRounded(row, 0.2f, 6, PANEL_LIGHT);
            g_pointerCursor = true;
        }
        if (IsClicked(row))
        {
            LoadDeviceIntoForm(s, device);
            s.deviceMessage.info("Device " + std::to_string(device.id) + " loaded into the form.");
        }

        int textY = y + 9;
        DrawUIText(std::to_string(device.id).c_str(), columns[0], textY, 14, TEXT_WHITE);
        DrawFitText(device.name, columns[1], textY, 14, 128, TEXT_WHITE);
        DrawFitText(device.type, columns[2], textY, 13, 98, TEXT_GREY);
        DrawFitText(device.ipAddress, columns[3], textY, 13, 102, TEXT_GREY);
        DrawUIText(std::to_string(app.getConnectedDeviceIds(device.id).size()).c_str(),
                 columns[4] + 10, textY, 13, TEXT_GREY);
        DrawTag(device.status, columns[5], y + 6, 122);
        y += rowHeight;
    }
    DrawScrollInfo(680, 750, scroll, visible, (int)devices.size());
}

// ---------------------------------------------------------------------------
// Incidents (singly linked list + binary search tree)
// ---------------------------------------------------------------------------

static void ClearIncidentForm(GuiState& s)
{
    ClearField(s.incidentId);
    ClearField(s.incidentDevice);
    ClearField(s.incidentType);
    ClearField(s.incidentDescription);
    SetField(s.incidentSeverity, "Medium");
    SetField(s.incidentStatus, "Open");
}

static void LoadIncidentIntoForm(GuiState& s, const Incident& incident)
{
    SetField(s.incidentId, std::to_string(incident.id));
    SetField(s.incidentDevice, std::to_string(incident.affectedDeviceId));
    SetField(s.incidentType, incident.type);
    SetField(s.incidentDescription, incident.description);
    SetField(s.incidentSeverity, incident.severity);
    SetField(s.incidentStatus, incident.status);
}

static bool ReadIncidentForm(GuiState& s, Incident& incident)
{
    if (!ParseId(s.incidentId.text, incident.id))
    {
        s.incidentMessage.error("Enter a positive whole number for the incident ID.");
        return false;
    }
    if (!ParseId(s.incidentDevice.text, incident.affectedDeviceId))
    {
        s.incidentMessage.error("Enter the ID of the affected device.");
        return false;
    }
    if (s.incidentType.text[0] == '\0' || s.incidentSeverity.text[0] == '\0' ||
        s.incidentStatus.text[0] == '\0')
    {
        s.incidentMessage.error("Fill in the type, severity and status.");
        return false;
    }
    incident.type = s.incidentType.text;
    incident.description = s.incidentDescription.text;
    incident.severity = s.incidentSeverity.text;
    incident.status = s.incidentStatus.text;
    return true;
}

// Draws the incident ID tree. The shape is rebuilt from the backend's
// pre-order traversal: inserting IDs in pre-order recreates the same BST.
static void DrawBstDiagram(GuiState& s, Rectangle area)
{
    std::vector<int> preorder = s.app.getIncidentIdsPreorder();
    if (preorder.empty())
    {
        DrawUIText("The tree is empty. Add an incident to insert its ID.",
                 (int)area.x, (int)area.y + 10, 14, TEXT_DIM);
        return;
    }

    struct DrawNode
    {
        int id;
        int left;
        int right;
        int depth;
        int order; // position in an in-order walk, used for x
    };
    std::vector<DrawNode> nodes;
    int maxDepth = 0;
    for (int id : preorder)
    {
        int depth = 0;
        int index = nodes.empty() ? -1 : 0;
        int parent = -1;
        bool goLeft = false;
        while (index != -1)
        {
            parent = index;
            goLeft = id < nodes[index].id;
            index = goLeft ? nodes[index].left : nodes[index].right;
            depth++;
        }
        nodes.push_back({id, -1, -1, depth, 0});
        if (parent != -1)
        {
            if (goLeft)
                nodes[parent].left = (int)nodes.size() - 1;
            else
                nodes[parent].right = (int)nodes.size() - 1;
        }
        if (depth > maxDepth)
            maxDepth = depth;
    }

    // In-order positions give each node its own column.
    std::vector<int> stack;
    int current = 0;
    int counter = 0;
    while (current != -1 || !stack.empty())
    {
        while (current != -1)
        {
            stack.push_back(current);
            current = nodes[current].left;
        }
        current = stack.back();
        stack.pop_back();
        nodes[current].order = counter++;
        current = nodes[current].right;
    }

    int count = (int)nodes.size();
    float columnWidth = area.width / (float)count;
    float levelHeight = maxDepth > 0 ? (area.height - 32) / (float)maxDepth : 0;
    if (levelHeight > 46)
        levelHeight = 46;
    float radius = columnWidth / 2 - 2;
    if (radius > 16)
        radius = 16;
    if (radius < 7)
        radius = 7;

    auto position = [&](const DrawNode& node) {
        return Vector2{area.x + (node.order + 0.5f) * columnWidth,
                       area.y + 16 + node.depth * levelHeight};
    };

    for (const DrawNode& node : nodes)
    {
        if (node.left != -1)
            DrawLineEx(position(node), position(nodes[node.left]), 2, BORDER);
        if (node.right != -1)
            DrawLineEx(position(node), position(nodes[node.right]), 2, BORDER);
    }

    // Traversal animation: one node every 0.6 seconds.
    int shown = 0;
    bool animating = false;
    if (!s.traversal.empty())
    {
        shown = (int)((GetTime() - s.traversalStart) / 0.6) + 1;
        animating = shown <= (int)s.traversal.size();
        if (shown > (int)s.traversal.size())
            shown = (int)s.traversal.size();
    }

    int fontSize = radius >= 13 ? 13 : 10;
    for (const DrawNode& node : nodes)
    {
        Vector2 p = position(node);
        int visitIndex = -1;
        for (int i = 0; i < shown; i++)
            if (s.traversal[i] == node.id)
                visitIndex = i;

        Color fill = PANEL_LIGHT;
        Color ring = CYBER_BLUE;
        if (visitIndex != -1)
        {
            fill = (animating && visitIndex == shown - 1) ? Fade(ACCENT_YELLOW, 0.55f)
                                                           : Fade(CYBER_BLUE, 0.55f);
        }
        if (node.id == s.bstHighlightId)
        {
            fill = Fade(CYBER_GREEN, 0.5f);
            ring = CYBER_GREEN;
        }

        DrawCircleV(p, radius, fill);
        DrawCircleLinesV(p, radius, ring);
        std::string label = std::to_string(node.id);
        int width = MeasureUIText(label.c_str(), fontSize);
        DrawUIText(label.c_str(), (int)(p.x - width / 2.0f), (int)(p.y - fontSize / 2.0f), fontSize,
                 TEXT_WHITE);
        if (visitIndex != -1)
            DrawUIText(TextFormat("%d", visitIndex + 1), (int)(p.x + radius - 2),
                     (int)(p.y - radius - 8), 10, ACCENT_YELLOW);
    }
}

static void StartTraversal(GuiState& s, const char* name, const std::vector<int>& ids)
{
    s.traversal = ids;
    s.traversalStart = GetTime();
    s.bstHighlightId = 0;
    if (ids.empty())
        s.bstMessage.error("The tree is empty.");
    else
        s.bstMessage.ok(std::string(name) + ": " + JoinIds(ids, " -> "));
}

static void DrawIncidentsPage(GuiState& s)
{
    CyberTraceApp& app = s.app;
    DrawPageHeading("Incident Management",
                    "Incident records in a linked list, incident IDs indexed in a binary search tree.");

    Rectangle form = {280, 172, 360, 603};
    DrawPanel(form, "INCIDENT DETAILS");

    DrawInput("Incident ID", {300, 232, 150, 36}, s.incidentId);
    DrawInput("Affected Device ID", {470, 232, 150, 36}, s.incidentDevice);
    DrawInput("Incident Type (e.g. Malware)", {300, 294, 320, 36}, s.incidentType);
    DrawInput("Description", {300, 356, 320, 36}, s.incidentDescription);
    DrawChoices("Severity", 300, 418, SEVERITIES, 4, s.incidentSeverity);
    DrawChoices("Status", 300, 474, INCIDENT_STATUSES, 3, s.incidentStatus);

    if (DrawButton({300, 525, 155, 40}, "ADD INCIDENT", CYBER_GREEN))
    {
        Incident incident;
        Incident existing;
        Device device;
        if (ReadIncidentForm(s, incident))
        {
            if (app.searchIncident(incident.id, existing))
                s.incidentMessage.error("Incident ID " + std::to_string(incident.id) + " already exists.");
            else if (!app.searchDevice(incident.affectedDeviceId, device))
                s.incidentMessage.error("Device " + std::to_string(incident.affectedDeviceId) +
                                        " does not exist.");
            else
            {
                CyberTraceApp::Result result = app.addIncident(incident);
                if (Succeeded(result))
                {
                    s.incidentMessage.ok("Incident " + std::to_string(incident.id) +
                                         " added and its ID inserted in the BST." + HistoryNote(result));
                    ClearIncidentForm(s);
                    s.traversal.clear();
                }
                else
                    s.incidentMessage.error("Could not add the incident.");
            }
        }
    }

    if (DrawButton({465, 525, 155, 40}, "SEARCH"))
    {
        int id = 0;
        Incident found;
        if (!ParseId(s.incidentId.text, id))
            s.incidentMessage.error("Type an incident ID to search for.");
        else if (app.searchIncident(id, found))
        {
            LoadIncidentIntoForm(s, found);
            s.incidentMessage.ok("Incident " + std::to_string(id) + " found. Details loaded.");
        }
        else
            s.incidentMessage.error("No incident with ID " + std::to_string(id) + ".");
    }

    if (DrawButton({300, 575, 155, 40}, "UPDATE", ACCENT_ORANGE))
    {
        Incident incident;
        Incident existing;
        Device device;
        if (ReadIncidentForm(s, incident))
        {
            if (!app.searchIncident(incident.id, existing))
                s.incidentMessage.error("No incident with ID " + std::to_string(incident.id) + ".");
            else if (!app.searchDevice(incident.affectedDeviceId, device))
                s.incidentMessage.error("Device " + std::to_string(incident.affectedDeviceId) +
                                        " does not exist.");
            else
            {
                CyberTraceApp::Result result = app.updateIncident(incident);
                if (Succeeded(result))
                    s.incidentMessage.ok("Incident " + std::to_string(incident.id) +
                                         " updated. You can undo this on the History page." +
                                         HistoryNote(result));
                else
                    s.incidentMessage.error("Update failed.");
            }
        }
    }

    if (DrawButton({465, 575, 155, 40}, "DELETE", ACCENT_RED))
    {
        int id = 0;
        if (!ParseId(s.incidentId.text, id))
            s.incidentMessage.error("Type the ID of the incident to delete.");
        else
        {
            CyberTraceApp::Result result = app.deleteIncident(id);
            if (Succeeded(result))
            {
                s.incidentMessage.ok("Incident " + std::to_string(id) +
                                     " deleted from the list and the BST." + HistoryNote(result));
                ClearIncidentForm(s);
                s.traversal.clear();
                if (s.bstHighlightId == id)
                    s.bstHighlightId = 0;
            }
            else
                s.incidentMessage.error("No incident with ID " + std::to_string(id) + ".");
        }
    }

    if (DrawButton({300, 625, 320, 34}, "CLEAR FORM", PANEL_LIGHT))
    {
        ClearIncidentForm(s);
        s.incidentMessage.info("Form cleared.");
    }

    DrawMessage(s.incidentMessage, 300, 676, 320);
    DrawUIText("Tip: click a row in the table to load it.", 300, 745, 12, TEXT_DIM);

    // Incident table
    Rectangle list = {660, 172, 590, 268};
    DrawPanel(list, "INCIDENT RECORDS (LINKED LIST)");
    DrawUIText(TextFormat("%d in list", (int)app.countIncidents()), 1160, 192, 13, TEXT_GREY);

    const int columns[] = {680, 724, 790, 915, 1012, 1118};
    const char* headers[] = {"ID", "DEVICE", "TYPE", "SEVERITY", "STATUS", "DESCRIPTION"};
    for (int i = 0; i < 6; i++)
        DrawUIText(headers[i], columns[i], 222, 12, TEXT_GREY);
    DrawLine(680, 240, 1230, 240, BORDER);

    std::vector<Incident> incidents = app.getIncidents();
    const int rowHeight = 30;
    const int visible = 6;
    Rectangle tableArea = {660, 244, 590, (float)(visible * rowHeight)};
    int scroll = UpdateScroll(s.incidentScroll, tableArea, (int)incidents.size(), visible);

    if (incidents.empty())
        DrawUIText("No incidents recorded yet.", 680, 254, 15, TEXT_GREY);

    int y = 245;
    for (int i = scroll; i < (int)incidents.size() && i < scroll + visible; i++)
    {
        const Incident& incident = incidents[i];
        Rectangle row = {672, (float)y, 566, (float)rowHeight - 2};
        if (IsHovered(row))
        {
            DrawRectangleRounded(row, 0.2f, 6, PANEL_LIGHT);
            g_pointerCursor = true;
        }
        if (IsClicked(row))
        {
            LoadIncidentIntoForm(s, incident);
            s.incidentMessage.info("Incident " + std::to_string(incident.id) + " loaded into the form.");
        }

        int textY = y + 8;
        DrawUIText(std::to_string(incident.id).c_str(), columns[0], textY, 13, TEXT_WHITE);
        DrawUIText(std::to_string(incident.affectedDeviceId).c_str(), columns[1], textY, 13,
                 app.deviceExists(incident.affectedDeviceId) ? TEXT_GREY : ACCENT_RED);
        DrawFitText(incident.type, columns[2], textY, 13, 118, TEXT_WHITE);
        DrawTag(incident.severity, columns[3], y + 4, 92);
        DrawTag(incident.status, columns[4], y + 4, 102);
        DrawFitText(incident.description, columns[5], textY, 12, 112, TEXT_GREY);
        y += rowHeight;
    }
    DrawScrollInfo(680, 424, scroll, visible, (int)incidents.size());

    // BST panel
    Rectangle bst = {660, 452, 590, 323};
    DrawPanel(bst, "INCIDENT ID INDEX (BINARY SEARCH TREE)");

    DrawInput("Find ID", {680, 510, 100, 34}, s.bstSearchId);
    if (DrawButton({790, 510, 105, 34}, "SEARCH BST"))
    {
        int id = 0;
        s.traversal.clear();
        if (!ParseId(s.bstSearchId.text, id))
            s.bstMessage.error("Type an incident ID to look up in the tree.");
        else if (app.searchIncidentId(id))
        {
            s.bstHighlightId = id;
            s.bstMessage.ok("ID " + std::to_string(id) + " found in the BST (highlighted).");
        }
        else
        {
            s.bstHighlightId = 0;
            s.bstMessage.error("ID " + std::to_string(id) + " is not in the BST.");
        }
    }
    if (DrawButton({905, 510, 105, 34}, "IN-ORDER", PANEL_LIGHT))
        StartTraversal(s, "In-order", app.getIncidentIdsInorder());
    if (DrawButton({1018, 510, 105, 34}, "PRE-ORDER", PANEL_LIGHT))
        StartTraversal(s, "Pre-order", app.getIncidentIdsPreorder());
    if (DrawButton({1131, 510, 105, 34}, "POST-ORDER", PANEL_LIGHT))
        StartTraversal(s, "Post-order", app.getIncidentIdsPostorder());

    DrawFitText(s.bstMessage.text, 680, 556, 13, 550, s.bstMessage.color);

    DrawBstDiagram(s, {680, 580, 550, 182});
}

// ---------------------------------------------------------------------------
// Alerts (FIFO queue)
// ---------------------------------------------------------------------------

static void DrawAlertsPage(GuiState& s)
{
    CyberTraceApp& app = s.app;
    DrawPageHeading("Security Alerts", "Alerts wait in a FIFO queue: the oldest alert is processed first.");

    Rectangle form = {280, 172, 360, 603};
    DrawPanel(form, "NEW SECURITY ALERT");

    DrawInput("Alert ID", {300, 232, 150, 36}, s.alertId);
    DrawInput("Device ID", {470, 232, 150, 36}, s.alertDevice);
    DrawInput("Description", {300, 294, 320, 36}, s.alertDescription);
    DrawChoices("Severity", 300, 356, SEVERITIES, 4, s.alertSeverity);

    if (DrawButton({300, 400, 320, 40}, "ADD TO QUEUE (ENQUEUE)", CYBER_GREEN))
    {
        Alert alert;
        Device device;
        if (!ParseId(s.alertId.text, alert.id))
            s.alertMessage.error("Enter a positive whole number for the alert ID.");
        else if (!ParseId(s.alertDevice.text, alert.deviceId))
            s.alertMessage.error("Enter the ID of the device that raised the alert.");
        else if (s.alertDescription.text[0] == '\0')
            s.alertMessage.error("Enter a description for the alert.");
        else if (!app.searchDevice(alert.deviceId, device))
            s.alertMessage.error("Device " + std::to_string(alert.deviceId) + " does not exist.");
        else
        {
            alert.description = s.alertDescription.text;
            alert.severity = s.alertSeverity.text;
            CyberTraceApp::Result result = app.addAlert(alert);
            if (Succeeded(result))
            {
                s.alertMessage.ok("Alert " + std::to_string(alert.id) + " added to the rear of the queue." +
                                  HistoryNote(result));
                ClearField(s.alertId);
                ClearField(s.alertDescription);
            }
            else
                s.alertMessage.error("Alert ID " + std::to_string(alert.id) + " is already pending.");
        }
    }

    DrawLine(300, 462, 620, 462, BORDER);
    DrawUIText("PROCESS QUEUE", 300, 478, 16, TEXT_WHITE);

    if (DrawButton({300, 506, 320, 44}, "PROCESS NEXT ALERT (DEQUEUE)", ACCENT_ORANGE,
                   app.countPendingAlerts() > 0))
    {
        Alert processed;
        CyberTraceApp::Result result = app.processNextAlert(processed);
        if (Succeeded(result))
        {
            s.lastProcessedAlert = processed;
            s.hasProcessedAlert = true;
            s.alertMessage.ok("Alert " + std::to_string(processed.id) +
                              " removed from the front and processed." + HistoryNote(result));
        }
        else
            s.alertMessage.error("There are no pending alerts.");
    }

    DrawUIText("LAST PROCESSED ALERT", 300, 566, 13, TEXT_GREY);
    Rectangle last = {300, 586, 320, 96};
    DrawRectangleRounded(last, 0.1f, 6, PANEL_LIGHT);
    if (s.hasProcessedAlert)
    {
        const Alert& alert = s.lastProcessedAlert;
        DrawUIText(TextFormat("Alert #%d", alert.id), 314, 598, 16, TEXT_WHITE);
        DrawTag(alert.severity, 520, 596, 90);
        bool exists = app.deviceExists(alert.deviceId);
        DrawUIText(TextFormat("Device %d%s", alert.deviceId, exists ? "" : "  (device deleted)"), 314,
                 626, 13, exists ? TEXT_GREY : ACCENT_RED);
        DrawFitText(alert.description, 314, 652, 13, 295, TEXT_GREY);
    }
    else
    {
        DrawUIText("Nothing processed yet.", 314, 625, 14, TEXT_DIM);
    }

    DrawMessage(s.alertMessage, 300, 698, 320);

    // Queue view
    Rectangle queuePanel = {660, 172, 590, 603};
    DrawPanel(queuePanel, "PENDING ALERT QUEUE");
    DrawUIText(TextFormat("%d pending", (int)app.countPendingAlerts()), 1150, 192, 13, TEXT_GREY);

    std::vector<Alert> alerts = app.getPendingAlerts();
    if (alerts.empty())
    {
        DrawUIText("The queue is empty.", 680, 240, 16, TEXT_GREY);
        DrawUIText("front = rear = nullptr", 680, 266, 13, TEXT_DIM);
    }
    else
    {
        // Show up to five boxes: front ... rear.
        std::vector<int> boxes;
        int total = (int)alerts.size();
        if (total <= 5)
        {
            for (int i = 0; i < total; i++)
                boxes.push_back(i);
        }
        else
        {
            for (int i = 0; i < 3; i++)
                boxes.push_back(i);
            boxes.push_back(-1); // gap marker
            boxes.push_back(total - 1);
        }

        int x = 680;
        for (std::size_t b = 0; b < boxes.size(); b++)
        {
            int index = boxes[b];
            if (index == -1)
            {
                DrawUIText(TextFormat("+%d", total - 4), x + 22, 262, 16, TEXT_GREY);
                x += 70;
                continue;
            }
            const Alert& alert = alerts[index];
            Rectangle box = {(float)x, 236, 92, 70};
            Color accent = WordColor(alert.severity);
            DrawRectangleRounded(box, 0.15f, 6, PANEL_LIGHT);
            DrawRectangleRoundedLinesEx(box, 0.15f, 6, 1.5f, index == 0 ? ACCENT_ORANGE : BORDER);
            DrawRectangle(x + 8, 244, 4, 54, accent);
            DrawUIText(TextFormat("#%d", alert.id), x + 20, 241, 16, TEXT_WHITE);
            DrawUIText(TextFormat("Dev %d", alert.deviceId), x + 20, 264, 12, TEXT_GREY);
            DrawFitText(alert.severity, x + 20, 283, 11, 66, accent);

            if (index == 0)
                DrawUIText("FRONT", x + 26, 314, 12, ACCENT_ORANGE);
            if (index == total - 1)
                DrawUIText("REAR", x + 30, index == 0 ? 330 : 314, 12, CYBER_GREEN);

            if (b + 1 < boxes.size())
            {
                Vector2 start = {(float)x + 96, 271};
                Vector2 end = {(float)x + 112, 271};
                DrawLineEx(start, end, 2, TEXT_GREY);
                DrawTriangle({end.x + 6, end.y}, {end.x, end.y - 5}, {end.x, end.y + 5}, TEXT_GREY);
            }
            x += 118;
        }
        DrawUIText("Processed here  <--", 680, 348, 12, TEXT_DIM);
        DrawUIText("<--  New alerts join here", 1080, 348, 12, TEXT_DIM);
    }

    DrawLine(680, 372, 1230, 372, BORDER);
    const int columns[] = {680, 728, 780, 880, 990};
    const char* headers[] = {"POS", "ID", "DEVICE", "SEVERITY", "DESCRIPTION"};
    for (int i = 0; i < 5; i++)
        DrawUIText(headers[i], columns[i], 386, 12, TEXT_GREY);
    DrawLine(680, 404, 1230, 404, BORDER);

    const int rowHeight = 30;
    const int visible = 11;
    Rectangle tableArea = {660, 408, 590, (float)(visible * rowHeight)};
    int scroll = UpdateScroll(s.alertScroll, tableArea, (int)alerts.size(), visible);

    int y = 410;
    for (int i = scroll; i < (int)alerts.size() && i < scroll + visible; i++)
    {
        const Alert& alert = alerts[i];
        if (i == 0)
            DrawRectangleRounded({672, (float)y, 566, (float)rowHeight - 2}, 0.2f, 6,
                                 Fade(ACCENT_ORANGE, 0.12f));
        int textY = y + 8;
        DrawUIText(std::to_string(i + 1).c_str(), columns[0], textY, 13, TEXT_GREY);
        DrawUIText(std::to_string(alert.id).c_str(), columns[1], textY, 13, TEXT_WHITE);
        bool exists = app.deviceExists(alert.deviceId);
        DrawUIText(TextFormat("%d%s", alert.deviceId, exists ? "" : " (deleted)"), columns[2], textY, 13,
                 exists ? TEXT_GREY : ACCENT_RED);
        DrawTag(alert.severity, columns[3], y + 4, 96);
        DrawFitText(alert.description, columns[4], textY, 13, 235, TEXT_GREY);
        y += rowHeight;
    }
    DrawScrollInfo(680, 752, scroll, visible, (int)alerts.size());
}

// ---------------------------------------------------------------------------
// Investigation history (LIFO stack) and undo
// ---------------------------------------------------------------------------

static const char* UndoMessage(CyberTraceApp::UndoResult result)
{
    switch (result)
    {
        case CyberTraceApp::UndoResult::Undone:
            return "Undone. The record has its previous values again.";
        case CyberTraceApp::UndoResult::EmptyHistory:
            return "There is nothing to undo.";
        case CyberTraceApp::UndoResult::UnsupportedAction:
            return "Only device and incident updates can be undone.";
        case CyberTraceApp::UndoResult::RecordMissing:
            return "The record no longer exists, so it cannot be restored.";
        case CyberTraceApp::UndoResult::RecordChanged:
            return "The record changed since this update, so undo was refused.";
        case CyberTraceApp::UndoResult::RestoreFailed:
            return "The previous values could not be restored.";
        case CyberTraceApp::UndoResult::IncompleteHistory:
            return "Undo is disabled because a history entry is missing.";
    }
    return "Undo failed.";
}

static void DrawHistoryPage(GuiState& s)
{
    CyberTraceApp& app = s.app;
    DrawPageHeading("Investigation History",
                    "Every change is pushed onto a LIFO stack. The newest action is on top.");

    Rectangle stackPanel = {280, 172, 600, 603};
    DrawPanel(stackPanel, "INVESTIGATION STACK");
    DrawUIText(TextFormat("%d actions", (int)app.countActions()), 790, 192, 13, TEXT_GREY);

    std::vector<InvestigationActionSummary> history = app.getHistory();
    const int rowHeight = 46;
    const int visible = 11;
    Rectangle area = {280, 228, 600, (float)(visible * rowHeight)};
    int scroll = UpdateScroll(s.historyScroll, area, (int)history.size(), visible);

    if (history.empty())
    {
        DrawUIText("The stack is empty.", 300, 240, 16, TEXT_GREY);
        DrawUIText("top = nullptr", 300, 266, 13, TEXT_DIM);
    }

    int y = 230;
    for (int i = scroll; i < (int)history.size() && i < scroll + visible; i++)
    {
        const InvestigationActionSummary& action = history[i];
        bool isTop = (i == 0);
        Rectangle box = {360, (float)y, 500, 40};
        DrawRectangleRounded(box, 0.18f, 6, isTop ? Fade(CYBER_BLUE, 0.22f) : PANEL_LIGHT);
        if (isTop)
        {
            DrawRectangleRoundedLinesEx(box, 0.18f, 6, 1.5f, CYBER_BLUE);
            DrawUIText("TOP", 306, y + 13, 14, CYBER_BLUE);
            DrawTriangle({352, (float)y + 20}, {344, (float)y + 14}, {344, (float)y + 26}, CYBER_BLUE);
        }
        DrawUIText(TextFormat("#%d", action.actionId), 374, y + 13, 13, TEXT_DIM);
        int tagWidth = DrawTag(action.entityType, 420, y + 10, 100);
        DrawFitText(action.description, 420 + tagWidth + 10, y + 13, 14, 420 - tagWidth, TEXT_WHITE);
        y += rowHeight;
    }
    if (!history.empty() && scroll + visible >= (int)history.size())
        DrawUIText("bottom (oldest action)", 374, y + 2, 12, TEXT_DIM);
    DrawScrollInfo(300, 752, scroll, visible, (int)history.size());

    // Undo panel
    Rectangle undoPanel = {900, 172, 350, 603};
    DrawPanel(undoPanel, "UNDO");
    DrawUIText("Undo looks only at the top of the", 920, 214, 13, TEXT_GREY);
    DrawUIText("stack. If it is a device or incident", 920, 233, 13, TEXT_GREY);
    DrawUIText("update, the old values are restored", 920, 252, 13, TEXT_GREY);
    DrawUIText("and the entry is popped.", 920, 271, 13, TEXT_GREY);

    DrawUIText("ACTION ON TOP", 920, 302, 13, TEXT_GREY);
    InvestigationAction top;
    bool hasTop = app.peekLatestAction(top);
    Rectangle topBox = {920, 328, 310, 120};
    DrawRectangleRounded(topBox, 0.1f, 6, PANEL_LIGHT);
    if (hasTop)
    {
        bool undoable = top.undoSnapshot.index() != 0;
        DrawUIText(TextFormat("Action #%d", top.actionId), 934, 342, 16, TEXT_WHITE);
        DrawTag(top.entityType, 1140, 340, 80);
        DrawFitText(top.description, 934, 370, 14, 285, TEXT_GREY);
        DrawUIText(undoable ? "Can be undone" : "Cannot be undone (not an update)", 934, 410, 13,
                 undoable ? CYBER_GREEN : ACCENT_ORANGE);
    }
    else
    {
        DrawUIText("No actions yet.", 934, 378, 14, TEXT_DIM);
    }

    if (DrawButton({920, 468, 310, 46}, "UNDO LAST ACTION", ACCENT_ORANGE, hasTop))
    {
        CyberTraceApp::UndoResult result = app.undoLastAction();
        if (result == CyberTraceApp::UndoResult::Undone)
            s.historyMessage.ok(UndoMessage(result));
        else
            s.historyMessage.error(UndoMessage(result));
    }

    DrawMessage(s.historyMessage, 920, 530, 310);

    DrawLine(920, 590, 1230, 590, BORDER);
    DrawUIText("HOW TO TRY IT", 920, 606, 13, TEXT_GREY);
    DrawUIText("1. Update a device or incident.", 920, 630, 13, TEXT_DIM);
    DrawUIText("2. Come back here: it is on top.", 920, 650, 13, TEXT_DIM);
    DrawUIText("3. Press UNDO LAST ACTION.", 920, 670, 13, TEXT_DIM);
    DrawUIText("4. The old values are back.", 920, 690, 13, TEXT_DIM);
}

// ---------------------------------------------------------------------------
// Network (undirected graph, adjacency list)
// ---------------------------------------------------------------------------

static void ShowNeighbours(GuiState& s, int id)
{
    if (!s.app.deviceExists(id))
    {
        s.networkMessage.error("No device with ID " + std::to_string(id) + ".");
        return;
    }
    std::vector<int> neighbours = s.app.getConnectedDeviceIds(id);
    if (neighbours.empty())
        s.networkMessage.info("Device " + std::to_string(id) + " has no direct connections.");
    else
        s.networkMessage.ok("Device " + std::to_string(id) + " is connected to: " +
                            JoinIds(neighbours, ", "));
}

static bool ReadPair(GuiState& s, int& first, int& second)
{
    if (!ParseId(s.networkFirst.text, first) || !ParseId(s.networkSecond.text, second))
    {
        s.networkMessage.error("Enter both device IDs.");
        return false;
    }
    if (first == second)
    {
        s.networkMessage.error("A device cannot be connected to itself.");
        return false;
    }
    if (!s.app.deviceExists(first) || !s.app.deviceExists(second))
    {
        s.networkMessage.error("Both devices must exist.");
        return false;
    }
    return true;
}

static void DrawNetworkPage(GuiState& s)
{
    CyberTraceApp& app = s.app;
    DrawPageHeading("Network Topology",
                    "Devices are vertices and links are edges in an undirected adjacency-list graph.");

    Rectangle form = {280, 172, 360, 603};
    DrawPanel(form, "MANAGE CONNECTIONS");

    DrawInput("Device A", {300, 232, 150, 36}, s.networkFirst);
    DrawInput("Device B", {470, 232, 150, 36}, s.networkSecond);

    if (DrawButton({300, 282, 155, 40}, "CONNECT", CYBER_GREEN))
    {
        int first = 0;
        int second = 0;
        if (ReadPair(s, first, second))
        {
            CyberTraceApp::Result result = app.addConnection(first, second);
            if (Succeeded(result))
                s.networkMessage.ok("Linked " + std::to_string(first) + " and " +
                                    std::to_string(second) + "." + HistoryNote(result));
            else
                s.networkMessage.error("Those devices are already connected.");
        }
    }

    if (DrawButton({465, 282, 155, 40}, "DISCONNECT", ACCENT_RED))
    {
        int first = 0;
        int second = 0;
        if (ReadPair(s, first, second))
        {
            CyberTraceApp::Result result = app.removeConnection(first, second);
            if (Succeeded(result))
                s.networkMessage.ok("Removed the link between " + std::to_string(first) + " and " +
                                    std::to_string(second) + "." + HistoryNote(result));
            else
                s.networkMessage.error("Those devices are not connected.");
        }
    }

    if (DrawButton({300, 332, 320, 38}, "SHOW NEIGHBOURS OF DEVICE A"))
    {
        int id = 0;
        if (!ParseId(s.networkFirst.text, id))
            s.networkMessage.error("Enter a device ID in Device A.");
        else
        {
            s.selectedDevice = id;
            ShowNeighbours(s, id);
        }
    }

    DrawMessage(s.networkMessage, 300, 386, 320);

    DrawLine(300, 432, 620, 432, BORDER);
    DrawUIText("ADJACENCY LIST", 300, 446, 16, TEXT_WHITE);
    DrawUIText("Each vertex keeps a linked list of neighbours", 300, 468, 12, TEXT_DIM);

    std::vector<Device> devices = app.getDevices();
    const int rowHeight = 26;
    const int visible = 9;
    Rectangle listArea = {280, 490, 360, (float)(visible * rowHeight)};
    int scroll = UpdateScroll(s.adjacencyScroll, listArea, (int)devices.size(), visible);

    if (devices.empty())
        DrawUIText("No vertices yet.", 300, 496, 14, TEXT_GREY);

    int y = 494;
    for (int i = scroll; i < (int)devices.size() && i < scroll + visible; i++)
    {
        int id = devices[i].id;
        std::vector<int> neighbours = app.getConnectedDeviceIds(id);
        Color color = id == s.selectedDevice ? CYBER_BLUE : TEXT_WHITE;
        DrawUIText(TextFormat("%d", id), 300, y, 14, color);
        DrawUIText("->", 345, y, 14, TEXT_DIM);
        DrawFitText(neighbours.empty() ? std::string("(none)") : JoinIds(neighbours, " -> "), 370, y,
                    14, 250, neighbours.empty() ? TEXT_DIM : TEXT_GREY);
        y += rowHeight;
    }
    DrawScrollInfo(300, 752, scroll, visible, (int)devices.size());

    // Graph drawing
    Rectangle mapPanel = {660, 172, 590, 603};
    DrawPanel(mapPanel, "NETWORK MAP");
    DrawUIText("Left-click a device: Device A.  Right-click: Device B.", 680, 216, 12, TEXT_DIM);

    if (devices.empty())
    {
        DrawUIText("No devices yet. Add some on the Devices page,", 700, 460, 15, TEXT_GREY);
        DrawUIText("or press LOAD DEMO DATA on the Dashboard.", 700, 484, 15, TEXT_GREY);
        return;
    }

    const Vector2 centre = {955, 476};
    const float ringRadius = devices.size() == 1 ? 0.0f : 200.0f;
    const float nodeRadius = devices.size() > 16 ? 18.0f : 26.0f;
    std::vector<Vector2> positions;
    for (std::size_t i = 0; i < devices.size(); i++)
    {
        float angle = -PI / 2 + 2 * PI * (float)i / (float)devices.size();
        positions.push_back({centre.x + ringRadius * std::cos(angle),
                             centre.y + ringRadius * std::sin(angle)});
    }

    auto indexOf = [&](int id) {
        for (std::size_t i = 0; i < devices.size(); i++)
            if (devices[i].id == id)
                return (int)i;
        return -1;
    };

    // Edges: each undirected link is drawn once.
    for (std::size_t i = 0; i < devices.size(); i++)
    {
        for (int neighbour : app.getConnectedDeviceIds(devices[i].id))
        {
            int j = indexOf(neighbour);
            if (j == -1 || devices[i].id > neighbour)
                continue;
            bool highlighted = devices[i].id == s.selectedDevice || neighbour == s.selectedDevice;
            DrawLineEx(positions[i], positions[j], highlighted ? 3.0f : 2.0f,
                       highlighted ? CYBER_BLUE : Color{60, 80, 108, 255});
        }
    }

    std::vector<int> selectedNeighbours;
    if (s.selectedDevice != 0)
        selectedNeighbours = app.getConnectedDeviceIds(s.selectedDevice);

    for (std::size_t i = 0; i < devices.size(); i++)
    {
        const Device& device = devices[i];
        Vector2 p = positions[i];
        bool selected = device.id == s.selectedDevice;
        bool neighbour = false;
        for (int id : selectedNeighbours)
            if (id == device.id)
                neighbour = true;

        bool hover = CheckCollisionPointCircle(GetMousePosition(), p, nodeRadius);
        if (hover)
            g_pointerCursor = true;
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            s.selectedDevice = device.id;
            SetField(s.networkFirst, std::to_string(device.id));
            ShowNeighbours(s, device.id);
        }
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        {
            SetField(s.networkSecond, std::to_string(device.id));
            s.networkMessage.info("Device " + std::to_string(device.id) + " set as Device B.");
        }

        // Active devices get a neutral ring so green only means "neighbour".
        Color statusColor = device.status == "Active" ? Color{80, 110, 150, 255} : WordColor(device.status);
        Color fill = selected ? Fade(CYBER_BLUE, 0.6f) : (neighbour ? Fade(CYBER_GREEN, 0.35f) : PANEL_LIGHT);
        DrawCircleV(p, nodeRadius + (hover ? 2.0f : 0.0f), fill);
        DrawRing(p, nodeRadius - 1, nodeRadius + 1.5f, 0, 360, 36,
                 selected ? CYBER_BLUE : (neighbour ? CYBER_GREEN : statusColor));

        std::string label = std::to_string(device.id);
        int fontSize = nodeRadius > 20 ? 15 : 12;
        int width = MeasureUIText(label.c_str(), fontSize);
        DrawUIText(label.c_str(), (int)(p.x - width / 2.0f), (int)(p.y - fontSize / 2.0f), fontSize,
                 TEXT_WHITE);

        std::string name = Fit(device.name, 12, 110);
        int nameWidth = MeasureUIText(name.c_str(), 12);
        DrawUIText(name.c_str(), (int)(p.x - nameWidth / 2.0f), (int)(p.y + nodeRadius + 6), 12,
                 TEXT_GREY);
    }

    // Legend
    DrawCircle(690, 752, 6, Fade(CYBER_BLUE, 0.6f));
    DrawUIText("Selected", 702, 746, 12, TEXT_GREY);
    DrawCircle(780, 752, 6, Fade(CYBER_GREEN, 0.35f));
    DrawUIText("Neighbour", 792, 746, 12, TEXT_GREY);
    DrawRing({880, 752}, 5, 7, 0, 360, 24, ACCENT_RED);
    DrawUIText("Compromised", 892, 746, 12, TEXT_GREY);
    DrawRing({990, 752}, 5, 7, 0, 360, 24, ACCENT_ORANGE);
    DrawUIText("Isolated", 1002, 746, 12, TEXT_GREY);
}

// ---------------------------------------------------------------------------
// Frame: sidebar, header and the current page
// ---------------------------------------------------------------------------

static void DrawSidebar(GuiState& s)
{
    DrawRectangle(0, 0, 250, SCREEN_HEIGHT, SIDEBAR);
    DrawUIText("CYBER", 28, 28, 25, CYBER_BLUE);
    DrawUIText("TRACE", 28 + MeasureUIText("CYBER", 25) + 4, 28, 25, TEXT_WHITE);
    DrawUIText("SECURITY OPERATIONS", 29, 58, 10, TEXT_GREY);
    DrawUIText("WORKSPACE", 28, 125, 11, TEXT_GREY);

    const char* labels[] = {"Dashboard", "Devices", "Incidents", "Security Alerts",
                            "Investigation History", "Network"};
    const char* structures[] = {"Overview", "Linked list", "Linked list + BST", "Queue (FIFO)",
                                "Stack (LIFO)", "Graph"};
    const Page pages[] = {PAGE_DASHBOARD, PAGE_DEVICES, PAGE_INCIDENTS,
                          PAGE_ALERTS, PAGE_HISTORY, PAGE_NETWORK};

    for (int i = 0; i < 6; i++)
    {
        Rectangle r = {15, 150.0f + i * 62.0f, 220, 52};
        bool active = s.page == pages[i];
        bool hover = IsHovered(r);
        if (hover)
            g_pointerCursor = true;

        Color color = active ? Color{28, 65, 105, 255} : (hover ? Color{27, 43, 65, 255} : SIDEBAR);
        DrawRectangleRounded(r, 0.15f, 8, color);
        if (active)
            DrawRectangle((int)r.x, (int)r.y + 8, 4, (int)r.height - 16, CYBER_BLUE);

        DrawUIText(labels[i], (int)r.x + 22, (int)r.y + 6, 16, active ? TEXT_WHITE : TEXT_GREY);
        DrawUIText(structures[i], (int)r.x + 22, (int)r.y + 31, 11, active ? TEXT_GREY : TEXT_DIM);

        if (pages[i] == PAGE_ALERTS && s.app.countPendingAlerts() > 0)
        {
            std::string count = std::to_string(s.app.countPendingAlerts());
            int width = MeasureUIText(count.c_str(), 12) + 14;
            DrawRectangleRounded({r.x + r.width - width - 12, r.y + 15, (float)width, 22}, 0.5f, 6,
                                 ACCENT_RED);
            DrawUIText(count.c_str(), (int)(r.x + r.width - width - 5), (int)r.y + 20, 12, WHITE);
        }

        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && s.page != pages[i])
        {
            s.page = pages[i];
            g_activeField = nullptr;
            if (pages[i] == PAGE_HISTORY)
                s.historyMessage = StatusMessage();
        }
    }

    DrawUIText("CYBERTRACE PROJECT", 28, 735, 11, TEXT_GREY);
    DrawUIText("C++17 / RAYLIB 5.5", 28, 755, 10, TEXT_DIM);
}

static void DrawFrame(GuiState& s)
{
    g_fieldClicked = false;
    g_pointerCursor = false;
    Page pageAtStart = s.page;

    DrawRectangle(250, 0, SCREEN_WIDTH - 250, 76, HEADER);
    DrawUIText("CYBERSECURITY INCIDENT & NETWORK RECORD MANAGEMENT", 280, 30, 17, TEXT_WHITE);
    DrawCircle(1062, 38, 5, CYBER_GREEN);
    DrawUIText("BACKEND CONNECTED", 1076, 29, 12, TEXT_GREY);

    switch (s.page)
    {
        case PAGE_DASHBOARD: DrawDashboard(s); break;
        case PAGE_DEVICES: DrawDevicesPage(s); break;
        case PAGE_INCIDENTS: DrawIncidentsPage(s); break;
        case PAGE_ALERTS: DrawAlertsPage(s); break;
        case PAGE_HISTORY: DrawHistoryPage(s); break;
        case PAGE_NETWORK: DrawNetworkPage(s); break;
    }

    DrawSidebar(s);

    // Clicking anywhere that is not a text field stops typing.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !g_fieldClicked)
        g_activeField = nullptr;
    if (s.page != pageAtStart)
        g_activeField = nullptr;

    SetMouseCursor(g_pointerCursor ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}

#ifndef CYBERTRACE_GUI_NO_MAIN
// Works out the scale and centring offset for the current window size and
// converts mouse positions back to canvas coordinates.
static void UpdateUIScale()
{
    float width = (float)GetScreenWidth();
    float height = (float)GetScreenHeight();
    float scale = std::fmin(width / SCREEN_WIDTH, height / SCREEN_HEIGHT);
    if (scale < 0.5f)
        scale = 0.5f;

    g_uiScale = scale;
    g_uiOffset = {(width - SCREEN_WIDTH * scale) / 2.0f, (height - SCREEN_HEIGHT * scale) / 2.0f};
    SetMouseOffset(-(int)g_uiOffset.x, -(int)g_uiOffset.y);
    SetMouseScale(1.0f / scale, 1.0f / scale);
}

// Opens the window larger than 1280 x 800 when the screen has room for it.
static void FitWindowToMonitor()
{
    int monitor = GetCurrentMonitor();
    int monitorWidth = GetMonitorWidth(monitor);
    int monitorHeight = GetMonitorHeight(monitor);
    if (monitorWidth <= 0 || monitorHeight <= 0)
        return;

    float scale = std::fmin(monitorWidth * 0.94f / SCREEN_WIDTH, monitorHeight * 0.90f / SCREEN_HEIGHT);
    if (scale > 1.6f)
        scale = 1.6f;
    if (scale < 0.6f)
        scale = 0.6f;

    int width = (int)(SCREEN_WIDTH * scale);
    int height = (int)(SCREEN_HEIGHT * scale);
    Vector2 origin = GetMonitorPosition(monitor);
    SetWindowSize(width, height);
    SetWindowPosition((int)origin.x + (monitorWidth - width) / 2,
                      (int)origin.y + (monitorHeight - height) / 2);
}

int main()
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "CyberTrace | Security Management System");
    SetWindowMinSize(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    FitWindowToMonitor();
    SetExitKey(KEY_NULL); // Esc should not close the window while typing.
    SetTargetFPS(60);
    InitUIFonts();

    GuiState* state = new GuiState();

    while (!WindowShouldClose())
    {
        UpdateUIScale();

        BeginDrawing();
        ClearBackground(BACKGROUND);

        // Extend the sidebar and header colours into any spare space around
        // the canvas, so a maximised window looks continuous.
        int sidebarRight = (int)(g_uiOffset.x + 250 * g_uiScale);
        int headerBottom = (int)(g_uiOffset.y + 76 * g_uiScale);
        DrawRectangle(0, 0, sidebarRight, GetScreenHeight(), SIDEBAR);
        DrawRectangle(sidebarRight, 0, GetScreenWidth() - sidebarRight, headerBottom, HEADER);

        Camera2D camera = {};
        camera.offset = g_uiOffset;
        camera.zoom = g_uiScale;
        BeginMode2D(camera);
        DrawFrame(*state);
        EndMode2D();

        EndDrawing();
    }

    delete state;
    UnloadUIFonts();
    CloseWindow();
    return 0;
}
#endif
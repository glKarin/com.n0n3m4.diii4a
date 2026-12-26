
#include "r_imgui.h"
#include "imgui.h"

idCVar imgui_scale( "imgui_scale", "-1.0", CVAR_SYSTEM|CVAR_FLOAT|CVAR_ARCHIVE, "factor to scale ImGUI menus by (-1: auto)" );
idCVar imgui_fontScale( "imgui_fontScale", "-1.0", CVAR_SYSTEM|CVAR_FLOAT|CVAR_ARCHIVE, "factor to scale ImGUI font by (-1: auto)" );
idCVar imgui_cursorScale( "imgui_cursorScale", "-1.0", CVAR_SYSTEM|CVAR_FLOAT|CVAR_ARCHIVE, "factor to scale ImGUI soft cursor by (-1: auto)" );
idCVar imgui_scrollbarScale( "imgui_scrollbarScale", "-1.0", CVAR_SYSTEM|CVAR_FLOAT|CVAR_ARCHIVE, "factor to scale ImGUI scrollbar by (-1: auto)" );

enum imguiComponentFlag
{
    IGF_COMPONENT_SPACE = BIT(0),
    IGF_COMPONENT_CHECKBOX = BIT(1),
    IGF_COMPONENT_COMBO = BIT(2),
    IGF_COMPONENT_INPUT_FLOAT = BIT(3),
    IGF_COMPONENT_INT_SLIDER = BIT(4),
    IGF_COMPONENT_INPUT_INT = BIT(5),
    IGF_COMPONENT_INPUT_VECTOR = BIT(6),
    IGF_COMPONENT_INPUT = BIT(7),
    IGF_COMPONENT_BUTTON = BIT(8),
    IGF_COMPONENT_INPUT_VECTOR4 = BIT(9),
    IGF_COMPONENT_INPUT_INT4 = BIT(10),

    IGF_GROUP_RENDERER = BIT(11),
    IGF_GROUP_FRAMEWORK = BIT(12),
    IGF_GROUP_GUI = BIT(13),
    IGF_GROUP_GAME = BIT(14),
    IGF_GROUP_OTHER = BIT(15),
#ifdef _VULKAN
    IGF_GROUP_VULKAN = BIT(16),
#endif
    //IGF_GROUP_ABOUT = BIT(16),
};

typedef struct cvarSettingItem_s
{
    idCVar *cvar;
	idStr command;
	idStr name;
    int component;
    int flag;
    idList<char> options;
    idStrList values;
} cvarSettingItem_t;

typedef struct cvarSettingGroup_s
{
	idStr name;
    idList<cvarSettingItem_t> list;
} cvarSettingGroup_t;

class idImGuiSettings
{
public:
    idImGuiSettings(void) : visible(false), isInitialized(false) {}
    void AddOption(const char *name, const char *displayName = NULL, int flag = 0, const char *options = NULL);
    void Render(void);

public:
    bool visible;
    bool isInitialized;

protected:
    void RenderCheckboxCVar(const cvarSettingItem_t &item);
    void RenderComboCVar(const cvarSettingItem_t &item);
    void RenderFloatCVar(const cvarSettingItem_t &item);
    void RenderIntCVar(const cvarSettingItem_t &item);
	void RenderIntRangeCVar(const cvarSettingItem_t &item);
    void RenderVectorCVar(const cvarSettingItem_t &item);
    void RenderVector4CVar(const cvarSettingItem_t &item);
    void RenderInt4CVar(const cvarSettingItem_t &item);
    void RenderNullCVar(const cvarSettingItem_t &item);
    void RenderInputCVar(const cvarSettingItem_t &item);
    void RenderButtonCVar(const cvarSettingItem_t &item);

    void RenderToolTips(const idCVar *cvar);
    void RenderAbout(void) const;

    static void UpdateCVar(idCVar *cvar, int v);
    static void UpdateCVar(idCVar *cvar, float v);
    static void UpdateCVar(idCVar *cvar, bool v);
    static void UpdateCVar(idCVar *cvar, const char *v);
    static void ExecCommand(const char *cmd);

private:
    void RenderChangeLogs(void) const;
    void RenderNewCvars(void) const;
    void RenderUpdateCvars(void) const;
    void RenderRemoveCvars(void) const;
    void RenderNewCommands(void) const;
    void RenderUpdateCommands(void) const;
    void RenderRemoveCommands(void) const;

private:
    idList<cvarSettingGroup_s> options;
};

static idImGuiSettings imGuiSettings;

void idImGuiSettings::AddOption(const char *name, const char *displayName, int flag, const char *str)
{
	idCVar *cvar = NULL;
	bool isCmd = false;
	if(name && name[0])
	{
		isCmd = flag & IGF_COMPONENT_BUTTON;
		if(!isCmd)
		{
			cvar = cvarSystem->Find(name);
			if(!cvar)
				return;
			if(!(cvar->GetFlags() & CVAR_STATIC)) // check is built-in
				return;
			for(int i = 0; i < options.Num(); i++)
			{
				for(int m = 0; m < options[i].list.Num(); m++)
				{
					const cvarSettingItem_t &item = options[i].list[m];
					if(!item.cvar)
						continue;
					if(!idStr::Icmp(item.cvar->GetName(), name))
						return;
				}
			}
		}
		else
		{
			for(int i = 0; i < options.Num(); i++)
			{
				for(int m = 0; m < options[i].list.Num(); m++)
				{
					const cvarSettingItem_t &item = options[i].list[m];
					if(item.command.IsEmpty())
						continue;
					if(!idStr::Icmp(item.command, name))
						return;
				}
			}
		}
	}

    const char *gname;
    if(flag & IGF_GROUP_RENDERER) {
        gname = "Renderer";
    }
    else if(flag & IGF_GROUP_FRAMEWORK) {
        gname = "Framework";
    }
    else if(flag & IGF_GROUP_GUI) {
        gname = "GUI";
    }
    else if(flag & IGF_GROUP_GAME) {
        gname = "Game";
    }
    else if(flag & IGF_GROUP_OTHER) {
        gname = "Other";
    }
#ifdef _VULKAN
    else if(flag & IGF_GROUP_VULKAN) {
        gname = "Vulkan";
    }
#endif
    else if(cvar && (cvar->GetFlags() & CVAR_RENDERER)) {
        gname = "Renderer";
    }
    else if(cvar && (cvar->GetFlags() & CVAR_SYSTEM)) {
        gname = "Framework";
    }
    else if(cvar && (cvar->GetFlags() & CVAR_GUI)) {
        gname = "GUI";
    }
    else if(cvar && (cvar->GetFlags() & CVAR_GAME)) {
        gname = "Game";
    }
    else {
        gname = "Other";
    }
    cvarSettingGroup_t *group = NULL;
    for(int i = 0; i < options.Num(); i++)
    {
        if(!idStr::Icmp(options[i].name, gname))
        {
            group = &options[i];
            break;
        }
    }
    if(!group)
    {
        cvarSettingGroup_t g;
        g.name = gname;
        int i = options.Append(g);
        group = &options[i];
    }

    cvarSettingItem_t item;
	if(displayName && displayName[0])
		item.name = displayName;
	else if(cvar)
		item.name = cvar->GetName();
	else if(isCmd)
		item.name = name;
    item.cvar = cvar;
	if(isCmd)
		item.command = name;
    item.flag = flag;
    if(str && str[0])
    {
        bool isInt = cvar->GetFlags() & CVAR_INTEGER;
        idStrList ops;
        idStr::Split(ops, str, ';');
        for(int i = 0; i < ops.Num(); i++)
        {
            idStr &op = ops[i];
            idStr::StripWhitespace(op);
            idStr d;
            int index = op.Find('=');
            if(index != -1)
            {
                idStr v = op.Left(index);
                idStr::StripWhitespace(v);
                item.values.Append(v);
                d = op.Right(op.Length() - index - 1);
            }
            else
            {
                if(isInt)
                    item.values.Append(va("%d", i));
                else
                    item.values.Append(op);
                d = op;
            }
            idStr::StripWhitespace(d);
            for(int m = 0; m < d.Length(); m++)
                item.options.Append(d[m]);
            item.options.Append('\0');
        }
        item.options.Append('\0');
    }

    int comp = IGF_COMPONENT_SPACE;
    if(cvar)
    {
        if(item.flag & IGF_COMPONENT_CHECKBOX)
            comp = IGF_COMPONENT_CHECKBOX;
        else if(item.flag & IGF_COMPONENT_COMBO)
            comp = IGF_COMPONENT_COMBO;
        else if(item.flag & IGF_COMPONENT_INPUT_FLOAT)
            comp = IGF_COMPONENT_INPUT_FLOAT;
        else if(item.flag & IGF_COMPONENT_INT_SLIDER)
            comp = IGF_COMPONENT_INT_SLIDER;
        else if(item.flag & IGF_COMPONENT_INPUT_INT)
            comp = IGF_COMPONENT_INPUT_INT;
        else if(item.flag & IGF_COMPONENT_INPUT_VECTOR)
            comp = IGF_COMPONENT_INPUT_VECTOR;
        else if(item.flag & IGF_COMPONENT_INPUT_VECTOR4)
            comp = IGF_COMPONENT_INPUT_VECTOR4;
        else if(item.flag & IGF_COMPONENT_INPUT_INT4)
            comp = IGF_COMPONENT_INPUT_INT4;
        else if(item.flag & IGF_COMPONENT_INPUT)
            comp = IGF_COMPONENT_INPUT;
        else
        {
            if(cvar->GetFlags() & CVAR_BOOL)
                comp = IGF_COMPONENT_CHECKBOX;
            else if(cvar->GetFlags() & CVAR_FLOAT)
                comp = IGF_COMPONENT_INPUT_FLOAT;
            else if(cvar->GetFlags() & CVAR_INTEGER)
            {
                if(item.options.Num() > 0)
                    comp = IGF_COMPONENT_COMBO;
                else if(cvar->GetMaxValue() != cvar->GetMinValue())
                    comp = IGF_COMPONENT_INT_SLIDER;
                else
                    comp = IGF_COMPONENT_INPUT_INT;
            }
            else
                comp = IGF_COMPONENT_INPUT;
        }
    }
	else if(isCmd)
		comp = IGF_COMPONENT_BUTTON;

    item.component = comp;

    group->list.Append(item);
}

void idImGuiSettings::RenderToolTips(const idCVar *cvar)
{
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
    {
        const char *desc = cvar->GetDescription();
        if(desc && desc[0])
            ImGui::SetTooltip("<%s = %s>\n%s", cvar->GetName(), cvar->GetString(), desc);
        else
            ImGui::SetTooltip("<%s = %s>", cvar->GetName(), cvar->GetString());
    }
}

void idImGuiSettings::RenderCheckboxCVar(const cvarSettingItem_t &item)
{
    bool v = item.cvar->GetBool();
    if(ImGui::Checkbox(item.name.c_str(), &v))
    {
        UpdateCVar(item.cvar, v);
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderFloatCVar(const cvarSettingItem_t &item)
{
    float v = item.cvar->GetFloat();
    if(ImGui::InputFloat(item.name.c_str(), &v, 0.0f, 0.0f, "%.2f"))
    {
        UpdateCVar(item.cvar, v);
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderInputCVar(const cvarSettingItem_t &item)
{
    const char *val = item.cvar->GetString();
    char v[1024];
    idStr::Copynz(v, val, sizeof(v));
    if(ImGui::InputText(item.name.c_str(), v, sizeof(v) - 1))
    {
        UpdateCVar(item.cvar, v);
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderButtonCVar(const cvarSettingItem_t &item)
{
    if(ImGui::Button(item.name.c_str()))
    {
        ExecCommand(item.command);
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
    {
		const char *desc = item.command.c_str();
        ImGui::SetTooltip("<%s>\n%s", desc, item.name.c_str());
    }
}

void idImGuiSettings::RenderIntCVar(const cvarSettingItem_t &item)
{
    int v = item.cvar->GetInteger();
    if(ImGui::InputInt(item.name.c_str(), &v, 1, 1))
    {
        UpdateCVar(item.cvar, v);
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderVectorCVar(const cvarSettingItem_t &item)
{
    const char *val = item.cvar->GetString();
    float v[3] = { 0.0f, 0.0f, 0.0f };
    sscanf(val, "%f %f %f", &v[0], &v[1], &v[2]);
    if(ImGui::InputFloat3(item.name.c_str(), v, "%.2f"))
    {
        idStr str = va("%f %f %f", v[0], v[1], v[2]);
        UpdateCVar(item.cvar, str.c_str());
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderVector4CVar(const cvarSettingItem_t &item)
{
    const char *val = item.cvar->GetString();
    float v[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    sscanf(val, "%f %f %f %f", &v[0], &v[1], &v[2], &v[3]);
    if(ImGui::InputFloat4(item.name.c_str(), v, "%.2f"))
    {
        idStr str = va("%f %f %f %f", v[0], v[1], v[2], v[3]);
        UpdateCVar(item.cvar, str.c_str());
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderInt4CVar(const cvarSettingItem_t &item)
{
    const char *val = item.cvar->GetString();
    int v[4] = { 0 };
    float fv[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    sscanf(val, "%f %f %f %f", &fv[0], &fv[1], &fv[2], &fv[3]);
    v[0] = (int)fv[0];
    v[1] = (int)fv[1];
    v[2] = (int)fv[2];
    v[3] = (int)fv[3];
    if(ImGui::InputInt4(item.name.c_str(), v))
    {
        idStr str = va("%d %d %d %d", v[0], v[1], v[2], v[3]);
        UpdateCVar(item.cvar, str.c_str());
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderIntRangeCVar(const cvarSettingItem_t &item)
{
    int v = item.cvar->GetInteger();
    if(ImGui::DragInt(item.name.c_str(), &v, 1.0f, item.cvar->GetMinValue(), item.cvar->GetMaxValue(), "%d", ImGuiSliderFlags_ClampOnInput))
    {
        UpdateCVar(item.cvar, v);
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderNullCVar(const cvarSettingItem_t &item)
{
    if(item.name.IsEmpty())
        ImGui::Spacing();
    else
	    ImGui::SeparatorText(item.name.c_str());
}

void idImGuiSettings::RenderComboCVar(const cvarSettingItem_t &item)
{
    int select = 0;
    for(int i = 0; i < item.values.Num(); i++)
    {
        if(!idStr::Icmp(item.values[i], item.cvar->GetString()))
        {
            select = i;
            break;
        }
    }
    if(ImGui::Combo(item.name.c_str(), &select, item.options.Ptr()))
    {
        if(select >= 0 && select < item.values.Num())
            UpdateCVar(item.cvar, item.values[select]);
    }
    RenderToolTips(item.cvar);
}

void idImGuiSettings::RenderChangeLogs(void) const
{
    const char *ChangeLogs[] = {
#ifdef _RAVEN
#elif defined(_HUMANHEAD)
#else
#endif

            NULL
    };
    if(ChangeLogs[0])
    {
        ImGui::SeparatorText("Change log");
        {
            const char ** ptr;
            int i = 0;
            while(*(ptr = &ChangeLogs[i++]))
            {
                ImGui::TextWrapped("* %s", *ptr);
            }
        }
        ImGui::Spacing();
    }
}

void idImGuiSettings::RenderNewCvars(void) const
{
    const char *NewCvars[] = {
#ifdef _RAVEN
#elif defined(_HUMANHEAD)
#else
#endif

            NULL
    };

    if(NewCvars[0])
    {
        ImGui::SeparatorText("New cvars");
        {
            const char **ptr = &NewCvars[0];
            while(*ptr)
            {
                const idCVar *cvar = cvarSystem->Find(*ptr);
                ptr++;
                if(!cvar)
                    continue;
                idStr type;
                if(cvar->GetFlags() & CVAR_BOOL)
                    type = "bool";
                else if(cvar->GetFlags() & CVAR_FLOAT)
                    type = "float";
                else if(cvar->GetFlags() & CVAR_INTEGER)
                    type = "integer";
                else
                    type = "string";
                ImGui::TextWrapped("* %s(%s)\n- %s", cvar->GetName(), type.c_str(), cvar->GetDescription());
            }
        }
        ImGui::Spacing();
    }
}

void idImGuiSettings::RenderUpdateCvars(void) const
{
    const char *UpdateCvars[] = {
            //"harm_r_renderToolsMultithread", "1",
#ifdef _RAVEN
#elif defined(_HUMANHEAD)
#else
#endif

            NULL
    };

    if(UpdateCvars[0])
    {
        ImGui::SeparatorText("Update cvars");
        {
            const char **ptr = &UpdateCvars[0];
            while(*ptr)
            {
                const idCVar *cvar = cvarSystem->Find(*ptr);
                ptr += 2;
                if(!cvar)
                    continue;
                idStr type;
                if(cvar->GetFlags() & CVAR_BOOL)
                    type = "bool";
                else if(cvar->GetFlags() & CVAR_FLOAT)
                    type = "float";
                else if(cvar->GetFlags() & CVAR_INTEGER)
                    type = "integer";
                else
                    type = "string";
                ImGui::TextWrapped("* %s(%s) -> %s", cvar->GetName(), type.c_str(), *(ptr - 1));
            }
        }
        ImGui::Spacing();
    }
}

void idImGuiSettings::RenderRemoveCvars(void) const
{
    const char *RemoveCvars[] = {
#ifdef _RAVEN
#elif defined(_HUMANHEAD)
#else
#endif

            NULL
    };
    if(RemoveCvars[0])
    {
        ImGui::SeparatorText("Remove cvars");
        {
            const char **ptr = &RemoveCvars[0];
            while(*ptr)
            {
                ImGui::TextWrapped("* %s", *ptr);
                ptr++;
            }
        }
        ImGui::Spacing();
    }
}

void idImGuiSettings::RenderNewCommands(void) const
{
    const char *NewCommands[] = {
#ifdef _RAVEN
#elif defined(_HUMANHEAD)
#else
#endif

            NULL
    };
    if(NewCommands[0])
    {
        ImGui::SeparatorText("New commands");
        {
            const char **ptr = &NewCommands[0];
            while(*ptr)
            {
                const char *desc = Com_GetCommandDescription(*ptr);
                ImGui::TextWrapped("* %s\n- %s", *ptr, desc);
                ptr++;
            }
        }
        ImGui::Spacing();
    }
}

void idImGuiSettings::RenderUpdateCommands(void) const
{
    const char *UpdateCommands[] = {
#ifdef _RAVEN
#elif defined(_HUMANHEAD)
#else
#endif

            NULL
    };
    if(UpdateCommands[0])
    {
        ImGui::SeparatorText("Update commands");
        {
            const char **ptr = &UpdateCommands[0];
            while(*ptr)
            {
                ImGui::TextWrapped("* %s", *ptr);
                ptr++;
            }
        }
        ImGui::Spacing();
    }
}

void idImGuiSettings::RenderRemoveCommands(void) const
{
    const char *RemoveCommands[] = {
#ifdef _RAVEN
#elif defined(_HUMANHEAD)
#else
#endif

            NULL
    };
    if(RemoveCommands[0])
    {
        ImGui::SeparatorText("Remove commands");
        {
            const char **ptr = &RemoveCommands[0];
            while(*ptr)
            {
                ImGui::TextWrapped("* %s", *ptr);
                ptr++;
            }
        }
        ImGui::Spacing();
    }
}

void idImGuiSettings::RenderAbout(void) const
{
    if (ImGui::BeginTabItem("About"))
    {
        ImGui::SeparatorText("Build");
        {
            ImGui::LabelText("Version", _IDTECH4AMM_VERSION);
            ImGui::LabelText("Patch", "%d", _IDTECH4AMM_PATCH);
            ImGui::LabelText("Build time", _IDTECH4AMM_BUILD);
        }
        ImGui::Spacing();

        RenderChangeLogs();

        RenderNewCvars();

        RenderUpdateCvars();

        RenderRemoveCvars();

        RenderNewCommands();

        RenderUpdateCommands();

        RenderRemoveCommands();

        ImGui::EndTabItem();
    }
}

void idImGuiSettings::Render(void)
{
    visible = true;

    ImGui::Begin("idTech4A++ settings", &visible); // Create a window called "Hello, world!" and append into it.

    if(imgui_fontScale.IsModified())
    {
		if(imgui_fontScale.GetFloat() > 0.0f)
		{
			ImGui::SetWindowFontScale(imgui_fontScale.GetFloat());
		}
        imgui_fontScale.ClearModified();
    }
    if(imgui_scale.IsModified())
    {
		if(imgui_scale.GetFloat() > 0.0f)
		{
			// Arbitrary scale-up
			// FIXME: Put some effort into DPI awareness
			ImGui::GetStyle().ScaleAllSizes(imgui_scale.GetFloat());
		}
        imgui_scale.ClearModified();
    }
    if(imgui_cursorScale.IsModified())
    {
		if(imgui_cursorScale.GetFloat() > 0.0f)
		{
			ImGui::GetStyle().MouseCursorScale = imgui_cursorScale.GetFloat();
		}
        imgui_cursorScale.ClearModified();
    }
    if(imgui_scrollbarScale.IsModified())
    {
		if(imgui_scrollbarScale.GetFloat() > 0.0f)
		{
			ImGui::GetStyle().ScrollbarSize = imgui_scrollbarScale.GetFloat();
		}
        imgui_scrollbarScale.ClearModified();
    }

    if (ImGui::BeginTabBar("Special cvar and command"))
    {
        for(int i = 0; i < options.Num(); i++)
        {
            const cvarSettingGroup_t &group = options[i];
            if (ImGui::BeginTabItem(group.name.c_str()))
            {
                for(int m = 0; m < group.list.Num(); m++)
                {
                    const cvarSettingItem_t &item = group.list[m];
					bool disabled = item.cvar && (item.cvar->GetFlags() & (CVAR_INIT | CVAR_ROM));
					ImGui::BeginDisabled(disabled);
                    switch (item.component) {
                        case IGF_COMPONENT_CHECKBOX:
                            RenderCheckboxCVar(item);
                            break;
                        case IGF_COMPONENT_COMBO:
                            RenderComboCVar(item);
                            break;
                        case IGF_COMPONENT_INPUT_FLOAT:
                            RenderFloatCVar(item);
                            break;
                        case IGF_COMPONENT_INT_SLIDER:
                            RenderIntRangeCVar(item);
                            break;
                        case IGF_COMPONENT_INPUT_INT:
                            RenderIntCVar(item);
                            break;
                        case IGF_COMPONENT_INPUT_VECTOR:
                            RenderVectorCVar(item);
                            break;
                        case IGF_COMPONENT_INPUT_VECTOR4:
                            RenderVector4CVar(item);
                            break;
                        case IGF_COMPONENT_INPUT_INT4:
                            RenderInt4CVar(item);
                            break;
                        case IGF_COMPONENT_INPUT:
                            RenderInputCVar(item);
                            break;
                        case IGF_COMPONENT_BUTTON:
                            RenderButtonCVar(item);
                            break;
                        case IGF_COMPONENT_SPACE:
                            RenderNullCVar(item);
                            break;
                        default:
                            break;
                    }
					ImGui::EndDisabled();
                }
                ImGui::EndTabItem();
            }
        }

        RenderAbout();
        ImGui::EndTabBar();
    }
    ImGui::End();
}


void idImGuiSettings::UpdateCVar(idCVar *cvar, int v)
{
    RB_ImGui_PushCVarCallback(cvar->GetName(), v);
}

void idImGuiSettings::UpdateCVar(idCVar *cvar, float v)
{
    RB_ImGui_PushCVarCallback(cvar->GetName(), v);
}

void idImGuiSettings::UpdateCVar(idCVar *cvar, bool v)
{
    RB_ImGui_PushCVarCallback(cvar->GetName(), v);
}

void idImGuiSettings::UpdateCVar(idCVar *cvar, const char *v)
{
    RB_ImGui_PushCVarCallback(cvar->GetName(), v);
}

void idImGuiSettings::ExecCommand(const char *cmd)
{
    RB_ImGui_PushCmdCallback(cmd);
}

ID_INLINE static void ImGui_RegisterCvar(const char *name = NULL, const char *displayName = NULL, int flag = 0, const char *options = NULL)
{
    imGuiSettings.AddOption(name, displayName, flag, options);
}

ID_INLINE static void ImGui_RegisterCmd(const char *name = NULL, const char *displayName = NULL, int flag = 0)
{
    imGuiSettings.AddOption(name, displayName, flag);
}

ID_INLINE static void ImGui_RegisterLabel(const char *displayName = NULL, int flag = 0)
{
    imGuiSettings.AddOption(NULL, displayName, flag, NULL);
}

ID_INLINE static void ImGui_RegisterDivide(int flag = 0)
{
    imGuiSettings.AddOption(NULL, NULL, flag, NULL);
}

ID_INLINE static void ImGui_RegisterConsole(void)
{
    // console
    ImGui_RegisterLabel("Console", IGF_GROUP_FRAMEWORK);
    ImGui_RegisterCvar("harm_com_consoleHistory", "Record console history", IGF_COMPONENT_COMBO, "0=Don't save;1=Save on exit;2=Save on every command");
    ImGui_RegisterCvar("harm_con_float", "Float console");
    ImGui_RegisterCvar("harm_con_floatGeometry", "Float console geometry", IGF_COMPONENT_INPUT_INT4);
    ImGui_RegisterCvar("harm_con_floatZoomStep", "Zoom step of float console");
    ImGui_RegisterCvar("harm_con_alwaysShow", "Always show console");
    ImGui_RegisterCvar("harm_con_noBackground", "Don't draw console background");
    ImGui_RegisterDivide(IGF_GROUP_FRAMEWORK);
}

ID_INLINE static void ImGui_RegisterFileSystem(void)
{
    // filesystem
    ImGui_RegisterLabel("File System", IGF_GROUP_FRAMEWORK);
    ImGui_RegisterCvar("harm_fs_addon_extras", "Extras game addon resource path before add base game paths");
    ImGui_RegisterCvar("harm_fs_basepath_extras", "Extras base game paths(absolute system path)");
    ImGui_RegisterCvar("harm_fs_game_base_extras", "Extras game base name(extras fs_game_base)");
    ImGui_RegisterDivide(IGF_GROUP_FRAMEWORK);
}

ID_INLINE static void ImGui_RegisterFramework(void)
{
    // framework
    ImGui_RegisterLabel("Generic", IGF_GROUP_FRAMEWORK);
    ImGui_RegisterCvar("harm_r_maxAllocStackMemory", "Control memory allocation on heap or stack", IGF_GROUP_FRAMEWORK);
    ImGui_RegisterCvar("com_disableAutoSaves", "Don't create Autosaves on new map");
#ifdef _USE_SSE
    ImGui_RegisterCvar("harm_sys_useSSE", "Use MMX/SSE/SSE2 SIMD on 64-bits device");
#endif
#ifdef _ARM_SIMD_SSE2NEON
    ImGui_RegisterCvar("harm_sys_sse2neon", "Emulate MMX/SSE/SSE2 SIMD by sse2neon on arm32/arm64 device");
#endif
    ImGui_RegisterDivide(IGF_GROUP_FRAMEWORK);

    // console
    ImGui_RegisterConsole();

    // filesystem
    ImGui_RegisterFileSystem();
}

ID_INLINE static void ImGui_RegisterLighting(void)
{
    // lighting
    ImGui_RegisterLabel("Lighting", IGF_GROUP_RENDERER);
    ImGui_RegisterCvar("harm_r_lightingModel", "Lighting model", IGF_COMPONENT_COMBO, "0=No light;1=Phong;2=Blinn-Phong;3=PBR;4=Ambient");
    ImGui_RegisterCvar("harm_r_specularExponent", "Specular exponent in Phong");
    ImGui_RegisterCvar("harm_r_specularExponentBlinnPhong", "Specular exponent in Blinn-Phong");
    ImGui_RegisterCvar("harm_r_specularExponentPBR", "Specular exponent in PBR");
    ImGui_RegisterCvar("harm_r_PBRNormalCorrection", "Vertex normal correction in PBR(Surface smoothness)");
    ImGui_RegisterCvar("harm_r_PBRRMAOSpecularMap", "Is standard RAMO specular texture in PBR");
    ImGui_RegisterCvar("harm_r_PBRRoughnessCorrection", "Max roughness for old specular texture in PBR");
    ImGui_RegisterCvar("harm_r_PBRMetallicCorrection", "Min metallic for old specular texture in PBR");
#ifdef _GLOBAL_ILLUMINATION
    ImGui_RegisterCvar("harm_r_globalIllumination", "Render global illumination");
    ImGui_RegisterCvar("harm_r_globalIlluminationBrightness", "Global illumination brightness");
#endif
#ifdef _NO_LIGHT
    ImGui_RegisterCvar("r_noLight", "No lighting");
#endif
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);
}

#ifdef _SHADOW_MAPPING
ID_INLINE static void ImGui_RegisterShadowMapping(void)
{
    ImGui_RegisterLabel("Shadow mapping", IGF_GROUP_RENDERER);
    ImGui_RegisterCvar("r_useShadowMapping", "Soft shadow mapping", IGF_COMPONENT_CHECKBOX);
    ImGui_RegisterCvar("r_forceShadowMapsOnAlphaTestedSurfaces", "Shadow mapping on perforated surface");
    ImGui_RegisterCvar("harm_r_shadowMapAlpha", "Shadow mapping alpha");
    ImGui_RegisterCvar("harm_r_shadowMapCombine", "Combine local and global shadow mapping");
    ImGui_RegisterCvar("r_shadowMapSplits", "Cascaded shadow mapping with parallel lights", IGF_COMPONENT_INT_SLIDER);
    ImGui_RegisterCvar("harm_r_shadowMapNonParallelLightUltra", "Non-parallel light allow ultra quality shadow mapping");
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);
}
#endif

#ifdef _STENCIL_SHADOW_IMPROVE
ID_INLINE static void ImGui_RegisterStencilShadow(void)
{
    ImGui_RegisterLabel("Stencil shadow", IGF_GROUP_RENDERER);
    ImGui_RegisterCvar("harm_r_stencilShadowTranslucent", "Translucent stencil shadow");
    ImGui_RegisterCvar("harm_r_stencilShadowCombine", "Combine local and global stencil shadow");
    ImGui_RegisterCvar("harm_r_stencilShadowAlpha", "Stencil shadow alpha");
#ifdef _SOFT_STENCIL_SHADOW
    ImGui_RegisterCvar("harm_r_stencilShadowSoft", "Soft stencil shadow");
    ImGui_RegisterCvar("harm_r_stencilShadowSoftBias", "Soft stencil shadow sampler BIAS");
    ImGui_RegisterCvar("harm_r_shadowCarmackInverse", "Use Carmack-inverse on stencil testing for shadow");
    ImGui_RegisterCvar("harm_r_stencilShadowSoftCopyStencilBuffer", "Copy stencil buffer directly for soft stencil shadow", IGF_COMPONENT_COMBO, "0=Copy depth buffer and bind and renderer stencil buffer to texture directly;1=Copy stencil buffer to texture directly");
#endif
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);
}
#endif

ID_INLINE static void ImGui_RegisterImage(void)
{
    ImGui_RegisterLabel("Image", IGF_GROUP_RENDERER);
    ImGui_RegisterCvar("r_useETC1", "Use ETC1/RGBA4444 compression");
    ImGui_RegisterCvar("r_useETC1cache", "Cache compression textures");
#ifdef _OPENGLES3
    ImGui_RegisterCvar("r_useETC2", "Use ETC2 compression instead of RGBA4444");
#endif
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);
}

ID_INLINE static void ImGui_RegisterShader(void)
{
    ImGui_RegisterLabel("Shader", IGF_GROUP_RENDERER);
    ImGui_RegisterCvar("harm_r_useHighPrecision", "Use high precision float on GLSL shader", IGF_COMPONENT_CHECKBOX);
    ImGui_RegisterCvar("harm_r_shaderProgramDir", "External OpenGLES2 GLSL shader path");
#ifdef GL_ES_VERSION_3_0
    ImGui_RegisterCvar("harm_r_shaderProgramES3Dir", "External OpenGLES3 GLSL shader path");
    ImGui_RegisterCvar("harm_r_useGLSLShaderBinaryCache", "Use GLSL shader compiled binary cache", IGF_COMPONENT_COMBO, "0=Disable;1=Enable and check;2=Enable and uncheck");
#endif
    ImGui_RegisterCvar("reloadGLSLprograms", "Reload loaded GLSL shaders", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
    ImGui_RegisterCmd("exportGLSLShaderSource", "Export built-in GLSL shaders", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
    ImGui_RegisterCmd("printGLSLShaderSource", "Print built-in GLSL shaders", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
    ImGui_RegisterCmd("exportDevShaderSource", "Export built-in GLSL shaders for developer", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
    ImGui_RegisterCmd("cleanExternalGLSLShaderSource", "Remove external GLSL shaders directory", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
#ifdef GL_ES_VERSION_3_0
    ImGui_RegisterCmd("cleanGLSLShaderBinary", "Remove GLSL shader binaries directory", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
#endif
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);
}

ID_INLINE static void ImGui_RegisterRendererSystem(void)
{
    ImGui_RegisterLabel("System", IGF_GROUP_RENDERER);
#if !defined(__ANDROID__)
    ImGui_RegisterCvar("harm_r_openglVersion", "OpenGL version", IGF_COMPONENT_COMBO | IGF_GROUP_RENDERER, "GLES2=GLES 2.0;GLES3.0=GLES 3.0+;OpenGL_core=OpenGL desktop core;OpenGL_compatibility=OpenGL desktop compatibility");
#ifdef _MULTITHREAD
    ImGui_RegisterCvar("r_multithread", "Enable multi-threading rendering");
    ImGui_RegisterCmd("multithread", "Enable/disable multi-threading rendering", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
#endif
#endif
    ImGui_RegisterCvar("harm_r_clearVertexBuffer", "Clear vertex buffer on every frame", IGF_COMPONENT_COMBO, "0=No clear(original);1=Only free memory;2=Free memory and delete VBO(same as 1 if multi-threading)");
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);
}

ID_INLINE static void ImGui_RegisterRendererOther(void)
{
    ImGui_RegisterLabel("Other", IGF_GROUP_RENDERER);
    ImGui_RegisterCvar("r_screenshotFormat", "Screenshot image format", IGF_COMPONENT_COMBO, "0=TGA;1=BMP;2=PNG;3=JPG;4=DDS;5=EXP;6=HDR");
    ImGui_RegisterCvar("r_screenshotJpgQuality", "Screenshot quality for JPG", IGF_COMPONENT_INT_SLIDER);
    ImGui_RegisterCvar("r_screenshotPngCompression", "Screenshot compression level for PNG", IGF_COMPONENT_INT_SLIDER);
    ImGui_RegisterCvar("harm_r_debugOpenGL", "Enable OpenGL debug");
    ImGui_RegisterCvar("harm_r_autoAspectRatio", "Setup view aspect ratio automatic", IGF_COMPONENT_COMBO, "0=Manual;1=Setup r_aspectRatio to -1;2=Setup r_aspectRatio to 0,1,2 by screen size");
    ImGui_RegisterCmd("glConfig", "Print OpenGL config", IGF_COMPONENT_BUTTON | IGF_GROUP_RENDERER);
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);
}

ID_INLINE static void ImGui_RegisterRenderer(void)
{
    // lighting
    ImGui_RegisterLighting();

#ifdef _SHADOW_MAPPING
    ImGui_RegisterShadowMapping();
#endif

#ifdef _STENCIL_SHADOW_IMPROVE
    ImGui_RegisterStencilShadow();
#endif

    ImGui_RegisterLabel("Renderer", IGF_GROUP_RENDERER);
#ifdef _D3BFG_CULLING
    ImGui_RegisterCvar("harm_r_occlusionCulling", "DOOM3-BFG style occlusion culling", IGF_COMPONENT_CHECKBOX);
#endif
    ImGui_RegisterCvar("r_maxFps", "Max FPS", IGF_COMPONENT_INT_SLIDER);
    ImGui_RegisterCvar("r_renderMode", "Retro postprocess", IGF_COMPONENT_COMBO, "0=Doom;1=CGA;2=CGA Highres;3=Commodore 64;4=Commodore 64 Highres;5=Amstrad CPC 6128;6=Amstrad CPC 6128 Highres;7=Sega Genesis;8=Sega Genesis Highres;9=Sony PSX");
#ifdef _MULTITHREAD
    ImGui_RegisterCvar("harm_r_renderToolsMultithread", "Enable debug render on multithreading");
#endif
#ifdef _HUMANHEAD
    ImGui_RegisterCvar("harm_r_skipHHBeam", "Skip beam model render");
#endif
    ImGui_RegisterDivide(IGF_GROUP_RENDERER);

    ImGui_RegisterImage();

    ImGui_RegisterShader();

    ImGui_RegisterRendererSystem();

    ImGui_RegisterRendererOther();
}

ID_INLINE static void ImGui_RegisterGUI(void)
{
    // GUI
    ImGui_RegisterLabel("Generic", IGF_GROUP_GUI);
    ImGui_RegisterCvar("r_scaleMenusTo43", "4:3 aspect ratio GUI", IGF_GROUP_GUI | IGF_COMPONENT_COMBO, "0=Disable;1=Only main menu;2=All");
    ImGui_RegisterDivide(IGF_GROUP_GUI);

    ImGui_RegisterLabel("Font", IGF_GROUP_GUI);
    ImGui_RegisterCvar("harm_gui_wideCharLang", "Wide-character language support");
    ImGui_RegisterCvar("harm_gui_useD3BFGFont", "Using DOOM3-BFG new fonts");
#ifdef _RAVEN
    ImGui_RegisterCvar("harm_gui_defaultFont", "Default GUI font", IGF_COMPONENT_COMBO, "chain;lowpixel;marine;profont;r_strogg;strogg");
#endif
#ifdef _HUMANHEAD
    ImGui_RegisterCvar("harm_ui_translateAlienFont", "Translate alien font", IGF_COMPONENT_COMBO, "fonts;fonts/menu;");
    ImGui_RegisterCvar("harm_ui_translateAlienFontDistance", "Translate alien GUI max distance");
    ImGui_RegisterCvar("harm_ui_subtitlesTextScale", "Subtitles text scale");
#endif
    ImGui_RegisterDivide(IGF_GROUP_GUI);
}

#ifdef _RAVEN
ID_INLINE static void ImGui_RegisterQuake4(void)
{
    ImGui_RegisterCvar("harm_g_allowFireWhenFocusNPC", "Allow fire when focus NPC");
    ImGui_RegisterCvar("harm_g_mutePlayerFootStep", "Mute player footstep sound");
    ImGui_RegisterDivide(IGF_GROUP_GAME);

    ImGui_RegisterLabel("Full-body awareness", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_pm_fullBodyAwareness", "Enable full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessOffset", "View offset in full-body awareness", IGF_COMPONENT_INPUT_VECTOR);
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessHeadJoint", "Head joint in full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessFixed", "Don't attach view to head in full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessHeadVisible", "Hide head in full-body awareness");
    ImGui_RegisterCvar("harm_ui_showViewBody", "Show view body");
    ImGui_RegisterDivide(IGF_GROUP_GAME);

    ImGui_RegisterLabel("Bot", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_si_autoFillBots", "Fill bots automatic in MP game");
    ImGui_RegisterCvar("harm_g_autoGenAASFileInMPGame", "Generate bot AAS file in MP game");
    ImGui_RegisterCvar("harm_si_botLevel", "Bot difficult level");
    ImGui_RegisterCvar("harm_si_botWeapons", "Bot initial weapons");
    ImGui_RegisterCvar("harm_si_botAmmo", "Bot initial weapon ammo clips");
    ImGui_RegisterCvar("harm_g_botEnableBuiltinAssets", "Enable built-in bot assets");
    ImGui_RegisterCmd("fillBots", "Fill bots to limit", IGF_COMPONENT_BUTTON | IGF_GROUP_GAME);
    ImGui_RegisterCmd("cleanBots", "Disconnect all bots", IGF_COMPONENT_BUTTON | IGF_GROUP_GAME);
    ImGui_RegisterDivide(IGF_GROUP_GAME);
}
#endif

#ifdef _HUMANHEAD
ID_INLINE static void ImGui_RegisterPrey(void)
{
    ImGui_RegisterLabel("Full-body awareness", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_pm_fullBodyAwareness", "Enable full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessOffset", "View offset in full-body awareness", IGF_COMPONENT_INPUT_VECTOR);
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessHeadJoint", "Head joint in full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessFixed", "Don't attach view to head in full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessHeadVisible", "Hide head in full-body awareness");
    ImGui_RegisterDivide(IGF_GROUP_GAME);
}
#endif

ID_INLINE static void ImGui_RegisterDoom3(void)
{
    ImGui_RegisterCvar("harm_si_useCombatBboxInMPGame", "Players force use combat bbox in MP game");
    ImGui_RegisterDivide(IGF_GROUP_GAME);

    ImGui_RegisterLabel("Full-body awareness", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_pm_fullBodyAwareness", "Enable full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessOffset", "View offset in full-body awareness", IGF_COMPONENT_INPUT_VECTOR);
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessHeadJoint", "Head joint in full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessFixed", "Don't attach view to head in full-body awareness");
    ImGui_RegisterCvar("harm_pm_fullBodyAwarenessHeadVisible", "Hide head in full-body awareness");
    ImGui_RegisterCvar("harm_ui_showViewBody", "Show view body");

    ImGui_RegisterLabel("Flashlight", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_ui_showViewLight", "Enable player flashlight");
    ImGui_RegisterCvar("harm_ui_viewLightShader", "player view flashlight material texture/entityDef name");
    ImGui_RegisterCvar("harm_ui_viewLightOnWeapon", "Player flashlight follow weapon");
    ImGui_RegisterCvar("harm_ui_viewLightRadius", "Player flashlight radius", IGF_COMPONENT_INPUT_VECTOR);
    ImGui_RegisterCvar("harm_ui_viewLightOffset", "Player flashlight offset", IGF_COMPONENT_INPUT_VECTOR);
    ImGui_RegisterCvar("harm_ui_viewLightType", "Player flashlight type", IGF_COMPONENT_COMBO, "0=Spot light;1=Point light");
    ImGui_RegisterDivide(IGF_GROUP_GAME);

    ImGui_RegisterLabel("Bot", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_si_autoFillBots", "Fill bots automatic in MP game");
    ImGui_RegisterCvar("harm_g_autoGenAASFileInMPGame", "Generate bot AAS file in MP game");
    ImGui_RegisterCvar("harm_si_botLevel", "Bot difficult level");
    ImGui_RegisterCvar("harm_si_botWeapons", "Bot initial weapons");
    ImGui_RegisterCvar("harm_si_botAmmo", "Bot initial weapon ammo clips");
    ImGui_RegisterCvar("harm_g_botEnableBuiltinAssets", "Enable built-in bot assets");
    ImGui_RegisterCmd("fillBots", "Fill bots to limit", IGF_COMPONENT_BUTTON | IGF_GROUP_GAME);
    ImGui_RegisterCmd("cleanBots", "Disconnect all bots", IGF_COMPONENT_BUTTON | IGF_GROUP_GAME);
    ImGui_RegisterDivide(IGF_GROUP_GAME);

    ImGui_RegisterLabel("Rivensin Mod", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_pm_doubleJump", "Enable double-jump");
    ImGui_RegisterCvar("harm_pm_autoForceThirdPerson", "Third person view when start");
    ImGui_RegisterCvar("harm_pm_preferCrouchViewHeight", "Crouch view height in third person");
    ImGui_RegisterDivide(IGF_GROUP_GAME);
}

ID_INLINE static void ImGui_RegisterGame(void)
{
    // game
    ImGui_RegisterLabel("Generic", IGF_GROUP_GAME);
    ImGui_RegisterCvar("harm_g_skipHitEffect", "Skip hit effect in game when starting engine");
    ImGui_RegisterCmd("skipHitEffect", "Skip hit effect in game", IGF_COMPONENT_BUTTON | IGF_GROUP_GAME);

#ifdef _RAVEN
    ImGui_RegisterQuake4();
#elif defined(_HUMANHEAD)
    ImGui_RegisterPrey();
#else
    ImGui_RegisterDoom3();
#endif
}

ID_INLINE static void ImGui_RegisterOther(void)
{
    // other
    ImGui_RegisterLabel("ImGui", IGF_GROUP_OTHER);
    ImGui_RegisterCvar("imgui_scale", "ImGui scale", IGF_GROUP_OTHER);
    ImGui_RegisterCvar("imgui_fontScale", "ImGui font scale", IGF_GROUP_OTHER);
    ImGui_RegisterCvar("imgui_cursorScale", "ImGui soft cursor scale", IGF_GROUP_OTHER);
    ImGui_RegisterCvar("imgui_scrollbarScale", "ImGui scrollbar scale", IGF_GROUP_OTHER);
    ImGui_RegisterCmd(IG_COMMAND_NAME " reset position", "Reset ImGui position", IGF_COMPONENT_BUTTON | IGF_GROUP_OTHER);
    ImGui_RegisterCmd(IG_COMMAND_NAME " reset size", "Reset ImGui size", IGF_COMPONENT_BUTTON | IGF_GROUP_OTHER);
    ImGui_RegisterCmd(IG_COMMAND_NAME " close", "Close ImGui", IGF_COMPONENT_BUTTON | IGF_GROUP_OTHER);
    ImGui_RegisterDivide(IGF_GROUP_OTHER);
}

#ifdef _VULKAN
ID_INLINE static void ImGui_RegisterVulkan(void)
{
    // Vulkan
    ImGui_RegisterLabel("Vulkan", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("harm_r_renderBackend", "Render backend", IGF_COMPONENT_COMBO | IGF_GROUP_VULKAN, RB_OPENGL ";" RB_VULKAN);
    ImGui_RegisterCvar("r_vkUsePipelineCache", "Using pipeline cache", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkSetDebugInfo", "Setup object debug info", IGF_COMPONENT_COMBO | IGF_GROUP_VULKAN, "0=Disable;1=Enable;2=Enable and print");
    ImGui_RegisterCvar("r_vkEnableValidationLayer", "Enable validation layer", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkUseGlobalUniform", "Using global uniform", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkUseDynamicRendering", "Using dynamic rendering", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkPhysicalDevice", "Force select physical device", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkShrinkStagingBuffer", "Shrink staging buffer", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkOptimizeSPIRV", "Enable SPIRV optimizer", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("harm_r_shaderProgramVKDir", "External Vulkan GLSL shader path", IGF_GROUP_VULKAN);
    ImGui_RegisterDivide(IGF_GROUP_VULKAN);

    ImGui_RegisterLabel("Context", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextPipelineSize", "Global pipeline list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextPipelineGranularity", "Global pipeline list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextPipelineLayoutSize", "Global pipeline layout list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextPipelineLayoutGranularity", "Global pipeline layout list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextShaderSize", "Global shader list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextShaderGranularity", "Global shader list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextSamplerSize", "Global sampler list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextSamplerGranularity", "Global sampler list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextImageViewSize", "Global image view list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContexImageViewGranularity", "Global image view list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextImageSize", "Global image list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextImageGranularity", "Global image list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextBufferSize", "Global buffer list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkContextBufferGranularity", "Global buffer list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterDivide(IGF_GROUP_VULKAN);

    ImGui_RegisterLabel("Backend", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendSamplerSize", "Sampler list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendSamplerGranularity", "Sampler list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendFreeBuffersSize", "Defer free buffers list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendFreeBuffersGranularity", "Defer free buffers list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendPurgeImagesSize", "Defer purge images list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendPurgeImagesGranularity", "Defer purge images list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendPipelineLayoutSize", "Pipeline layout list initialize size", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkBackendPipelineLayoutGranularity", "Pipeline layout list allocation granularity", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkQueryFrameCount", "Query count in frame", IGF_GROUP_VULKAN);
    ImGui_RegisterCmd("vk_listPipelines", "List pipeline pool", IGF_COMPONENT_BUTTON | IGF_GROUP_VULKAN);
    ImGui_RegisterCmd("vk_listSamplers", "List sampler pool", IGF_COMPONENT_BUTTON | IGF_GROUP_VULKAN);
    ImGui_RegisterDivide(IGF_GROUP_VULKAN);

    ImGui_RegisterLabel("Buffer", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkStagingWriteBufferBlockSize", "Staging write buffer block size(Mb)", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkStagingReadBufferBlockSize", "Staging read buffer block size(Mb)", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkUniformBufferBlockSize", "Uniform buffer block size(Mb)", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkVertexBufferBlockSize", "Vertex buffer block size(Mb)", IGF_GROUP_VULKAN);
    ImGui_RegisterCvar("r_vkIndexBufferBlockSize", "Index buffer block size(Mb)", IGF_GROUP_VULKAN);
    ImGui_RegisterCmd("vk_listBuffers", "List buffer state", IGF_COMPONENT_BUTTON | IGF_GROUP_VULKAN);
    ImGui_RegisterDivide(IGF_GROUP_VULKAN);
}
#endif

void ImGui_RegisterOptions(void)
{
    if(imGuiSettings.isInitialized)
        return;

    // framework
    ImGui_RegisterFramework();

    // renderer
    ImGui_RegisterRenderer();

    // GUI
    ImGui_RegisterGUI();

	// game
    ImGui_RegisterGame();

	// other
    ImGui_RegisterOther();

#ifdef _VULKAN
    // Vulkan
    ImGui_RegisterVulkan();
#endif

    imGuiSettings.isInitialized = true;
}

static void ImGui_CloseSettings(void *)
{
    if(!imGuiSettings.visible)
    {
        RB_ImGui_Stop();
    }
}

static void ImGui_RenderSettings(void *)
{
    imGuiSettings.Render();
}

void R_ImGui_idTech4AmmSettings_f(const idCmdArgs &args)
{
    if(!R_ImGui_IsRunning())
    {
        ImGui_RegisterOptions();
		imgui_fontScale.SetModified();
		imgui_scale.SetModified();
		imgui_cursorScale.SetModified();
		imgui_scrollbarScale.SetModified();
        R_ImGui_Ready(ImGui_RenderSettings, NULL, ImGui_CloseSettings, NULL, !console->Active());
    }
}

void R_ImGui_Startup(void)
{
    cmdSystem->AddCommand("idTech4AmmSettings", R_ImGui_idTech4AmmSettings_f, CMD_FL_SYSTEM, "Show idTech4A++ new cvars and commands");
    cmdSystem->AddCommand(IG_COMMAND_NAME, R_ImGui_Command_f, CMD_FL_SYSTEM, "ImGui user command");
}

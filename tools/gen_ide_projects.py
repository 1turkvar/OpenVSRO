r"""Generate OpenVSRO.sln and the ide\*.vcxproj / *.vcxproj.filters files.

    py tools\gen_ide_projects.py

The solution is laid out like the original SRO_Server.sln: numbered solution folders
(10-Library, 20-Framework, 30-Common Servers, 40-ContentsServers, 50-Tools, 60-Client) with one
project per library, framework, server and client part. The numbers exist only in the solution:
the folders on disk keep the original source tree (JMX_Library, JMX_ServerFramework,
JMX_CommonServers, SilkroadOnline\...), so nothing on disk is renamed or moved.

The build itself is always the repository's nmake build: the projects are Makefile ("NMake")
projects, so the IDE runs build.cmd and uses the rest only for navigation and IntelliSense. A
project whose code has no nmake target of its own (BSLib, BSNet, EngineCommon, NavMesh_new,
ServerCommon, the quest scripts, ...: they are compiled into the targets that use them) is there
for navigation only and is left out of the solution build; ServerFramework builds "nmake all",
the libraries. The built projects form a dependency chain, so the IDE never runs two nmake builds
at once. The Rust certification server runs cargo.

Why the file lists are written out instead of using <ClCompile Include="...\**\*.cpp" />:
Visual Studio cannot put wildcard items into folders (Solution Explorer shows one flat list per
project) and warns about them on every load - "Wildcards and/or some other MSBuild constructs
used in project item definitions are not supported by the project editor". Rider resolves them
and shows the tree, which is why the two IDEs looked different. With the files listed and a
matching .vcxproj.filters, both show the same folders and neither warns. Run this script again
after adding or removing source files (or let Visual Studio do it: with real items it can add
and remove files itself).

Inside a project the folders mirror the source tree below the project's root; a project with
several roots gets one top folder per root.

Two configurations, both the same nmake build:

    Release   build.cmd <target>           /O2 /GL + /LTCG, output in build\bin  (what ships)
    Debug     build.cmd FAST=1 <target>    no /GL, no /LTCG, output in build\fast\bin

FAST=1 is the Makefile's own switch (see the FAST block at the top of the Makefile): the code
generation runs in the parallel compile instead of the single threaded LTCG link, which turns
SR_GameServer's 13 minute link into a short one. Both configurations are /Z7 /DEBUG builds with
a PDB next to the exe, so both can be debugged; Debug is the one to use while working, Release
the one to compare against the originals.
"""
import os
import subprocess
import sys
import uuid

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDE = os.path.join(ROOT, 'ide')

# A namespace of our own, so every GUID is stable: the same name always gives the same GUID and
# regenerating never changes the solution.
NS = uuid.UUID('6f5f4a1e-4a2d-5b7c-9e1f-0c3a8d2b6e74')

# The GUIDs the solution already had. Pinned so that regenerating keeps the identity of the
# projects and no one's .suo, .user or Rider settings are thrown away.
PINNED = {
    'SR_GameServer':  '{F468163B-C98B-5772-B728-9AA68ECCB7C7}',
    'GFXFileManager': '{E2D92AE6-5DFE-54A5-9D79-2E140408FB77}',
    'Launcher':       '{DE6BC5CD-C354-5329-BA0A-C0FCB2313983}',
    'Client':         '{47E0E1B5-565B-5F8F-BF29-A433397D83B9}',
    'Solution Items': '{C370682F-627D-5FCC-885A-B82FAC3C2176}',
    'OpenVSRO.sln':   '{14208B11-C63C-5FF7-B490-81930E3DA367}',
}

SOURCES = 'cpp', 'c'
HEADERS = 'h', 'hpp', 'inl'
OTHERS = 'rc', 'def'
RUST = 'rs', 'toml', 'xml', 'md'

# Everything the Makefile's CFLAGS define, without the code generation switches.
DEFINES = ('WIN32;NDEBUG;_WINDOWS;_WIN32_WINNT=0x0500;WIN32_LEAN_AND_MEAN;'
           '_SECURE_SCL_THROWS=1;_CRT_SECURE_NO_DEPRECATE')
INCLUDES = [
    '$(RepoRoot)', '$(RepoRoot)JMX_Library', '$(RepoRoot)JMX_ServerFramework',
    '$(RepoRoot)JMX_CommonServers',
    '$(RepoRoot)toolchain\\msvc8sp1\\VC\\include',
    '$(RepoRoot)toolchain\\msvc8sp1\\VC\\atlmfc\\include',
    '$(RepoRoot)toolchain\\msvc8sp1\\VC\\PlatformSDK\\Include',
]

CLIENT_INCLUDES = [
    '$(RepoRoot)JMX_Library\\BSLib\\ClientStl', '$(RepoRoot)ThirdParty\\DirectX\\DX90\\Include',
    '$(RepoRoot)SilkroadOnline\\Client', '$(RepoRoot)SilkroadOnline',
    '$(RepoRoot)ThirdParty\\zlib-1.1.4',
]
LAUNCHER_INCLUDES = [
    '$(RepoRoot)SilkroadOnline\\Client', '$(RepoRoot)SilkroadOnline',
    '$(RepoRoot)ThirdParty\\zlib-1.1.4',
]

LIB, FW, COMMON, CONTENTS, TOOLS, CLIENT = ('10-Library', '20-Framework', '30-Common Servers',
                                           '40-ContentsServers', '50-Tools', '60-Client')
# The solution folders, in this order (the numbers sort them in the IDE as well).
SOLUTION_FOLDERS = [LIB, FW, COMMON, CONTENTS, TOOLS, CLIENT]

# Each project: the solution folder, the name, the nmake target (None: navigation only), the file
# the target produces in the bin folder of the build (an exe is also the debugger's command), the
# source roots, source path prefixes to leave out, extra defines, extra include folders.
PROJECTS = [
    (LIB, 'BSLib', None, None, ['JMX_Library/BSLib'], [], [], []),
    (LIB, 'BSNet', None, None, ['JMX_Library/BSNet'], [], [], []),
    (LIB, 'EngineCommon', None, None, ['JMX_Library/EngineCommon'], [], [], []),
    (LIB, 'GFXFileManager', 'gfxfilemanager', 'GFXFileManager.dll',
     [('JMX_Library/gfx/GFXFileManager', 'DLL'), ('JMX_Library/GFXFileManager', 'Interface')],
     [], [], []),
    (LIB, 'gfxmainframe', None, None, ['JMX_Library/gfx/gfxmainframe'], [], ['SRO_CLIENT'],
     CLIENT_INCLUDES),
    (LIB, 'NavMesh_new', None, None, ['JMX_Library/NavMesh_new'], [], [], []),
    (LIB, 'ThirdParty', None, None, ['ThirdParty'], [], [], []),
    (FW, 'ClientNet', None, None, ['Common/Framework'], [], ['SRO_CLIENT'], CLIENT_INCLUDES),
    (FW, 'ServerFramework', 'all', None, ['JMX_ServerFramework'], [], [], []),
    (COMMON, 'AgentServer', 'agent', 'AgentServer.exe', ['JMX_CommonServers/AgentServer'],
     [], [], []),
    (COMMON, 'DownloadServer', 'download', 'DownloadServer.exe',
     ['JMX_CommonServers/DownloadServer'], [], [], []),
    (COMMON, 'FarmManager', 'farm', 'FarmManager.exe', ['JMX_CommonServers/FarmManager'],
     [], [], []),
    (COMMON, 'GatewayServer', 'gateway', 'GatewayServer.exe',
     ['JMX_CommonServers/GatewayServer'], [], [], []),
    (COMMON, 'GlobalManager', 'global', 'GlobalManager.exe', ['JMX_CommonServers/GlobalManager'],
     [], [], []),
    (COMMON, 'MachineManager', 'machine', 'MachineManager.exe',
     ['JMX_CommonServers/MachineManager'], [], [], []),
    (CONTENTS, 'SR_GameServer', 'gameserver', 'SR_GameServer.exe',
     ['SilkroadOnline/Server/SR_GameServer'], ['SilkroadOnline/Server/SR_GameServer/Quest/'],
     [], []),
    (CONTENTS, 'SR_Quest', None, None, ['SilkroadOnline/Server/SR_GameServer/Quest'], [], [], []),
    (CONTENTS, 'SR_ShardManager', 'shard', 'SR_ShardManager.exe',
     ['SilkroadOnline/Server/SR_ShardManager'], [], [], []),
    (CONTENTS, 'ServerCommon', None, None, ['SilkroadOnline/Server/ServerCommon'], [], [], []),
    (CLIENT, 'Client', 'client', 'sro_client.exe', ['SilkroadOnline/Client/client'], [],
     ['SRO_CLIENT'], CLIENT_INCLUDES),
    (CLIENT, 'Landscape', None, None, ['SilkroadOnline/Client/Landscape'], [], ['SRO_CLIENT'],
     CLIENT_INCLUDES),
    (CLIENT, 'Launcher', 'launcher', 'Silkroad.exe', ['SilkroadOnline/Client/Launcher'], [],
     ['AUTOFILEMANAGER_LAUNCHER', 'BS_LINKS_MFC'], LAUNCHER_INCLUDES),
]

# The Rust certification / billing server: a Makefile project that runs cargo (on PATH).
CERT_FOLDER, CERT_NAME, CERT_ROOT = TOOLS, 'CertificationServer', 'tools/CertificationServer'

# The two configurations: name, the macro build.cmd gets before the target, the build folder,
# the cargo profile of the certification server.
CONFIGS = [('Release', '', 'build', 'release'), ('Debug', 'FAST=1 ', 'build\\fast', 'debug')]

VCXPROJ_TYPE = '{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}'
FOLDER_TYPE = '{2150E333-8FDC-42A3-9474-1A3956D46DE8}'


def guid(name):
    if name in PINNED:
        return PINNED[name]
    return '{%s}' % str(uuid.uuid5(NS, name)).upper()


def tracked(root):
    """Every file git knows about under root, so nothing generated or left over gets in."""
    out = subprocess.check_output(['git', 'ls-files', '-z', '--', root], cwd=ROOT)
    return [p for p in out.decode('utf-8').split('\0') if p]


def classify(path, rust=False):
    ext = path.rsplit('.', 1)[-1].lower() if '.' in path else ''
    if rust:
        return 'None' if ext in RUST else None
    if ext in SOURCES:
        return 'ClCompile'
    if ext in HEADERS:
        return 'ClInclude'
    if ext in OTHERS:
        return 'None'
    return None


def items(roots, exclude=(), rust=False):
    """[(item kind, path relative to ide\\, folder in Solution Explorer)], sorted.

    With one root the folders are the directories below it; with several roots each root is a
    top folder of its own, named after its last path part or the label given with it
    ((root, label) instead of root).
    """
    found = []
    for root in roots:
        label = None
        if isinstance(root, tuple):
            root, label = root
        paths = [p for p in tracked(root) if classify(p, rust)
                 and not any(p.startswith(x) for x in exclude)]
        label = label or root.rsplit('/', 1)[-1]
        for path in paths:
            parts = path[len(root) + 1:].split('/')[:-1]   # the directories, without the file
            if len(roots) > 1:
                parts.insert(0, label)
            found.append((classify(path, rust), '..\\' + path.replace('/', '\\'),
                          '\\'.join(parts)))
    return sorted(found, key=lambda i: (i[2].lower(), i[1].lower()))


def folders(found):
    """Every folder of the project and all of its parents, parents first."""
    all_of_them = set()
    for _, _, folder in found:
        if not folder:
            continue
        parts = folder.split('\\')
        for n in range(1, len(parts) + 1):
            all_of_them.add('\\'.join(parts[:n]))
    return sorted(all_of_them, key=lambda f: (f.count('\\'), f.lower()))


def write(path, text):
    with open(path, 'w', encoding='utf-8-sig', newline='\r\n') as f:
        f.write(text.replace('\r\n', '\n'))
    print('    ' + os.path.relpath(path, ROOT))


def project_header(out, name, comment):
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.extend(comment)
    out.append('<Project DefaultTargets="Build" ToolsVersion="15.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <ItemGroup Label="ProjectConfigurations">')
    for cfg in CONFIGS:
        out.append('    <ProjectConfiguration Include="%s|Win32">' % cfg[0])
        out.append('      <Configuration>%s</Configuration>' % cfg[0])
        out.append('      <Platform>Win32</Platform>')
        out.append('    </ProjectConfiguration>')
    out.append('  </ItemGroup>')
    out.append('  <PropertyGroup Label="Globals">')
    out.append('    <ProjectGuid>%s</ProjectGuid>' % guid(name))
    out.append('    <ProjectName>%s</ProjectName>' % name)
    out.append('    <Keyword>MakeFileProj</Keyword>')
    out.append('  </PropertyGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />')
    out.append('  <PropertyGroup Label="Configuration">')
    out.append('    <ConfigurationType>Makefile</ConfigurationType>')
    out.append('    <PlatformToolset>$(DefaultPlatformToolset)</PlatformToolset>')
    out.append('  </PropertyGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />')
    out.append('  <ImportGroup Label="PropertySheets">')
    out.append('    <Import Project="OpenVSRO.props" />')
    out.append('  </ImportGroup>')


def project_items(out, found):
    for kind in ('ClCompile', 'ClInclude', 'None'):
        group = [i for i in found if i[0] == kind]
        if not group:
            continue
        out.append('  <ItemGroup>')
        out.extend('    <%s Include="%s" />' % (kind, path) for _, path, _ in group)
        out.append('  </ItemGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />')
    out.append('</Project>')


def vcxproj(folder, name, target, output, roots, exclude, defines, includes):
    found = items(roots, exclude)
    inc = ';'.join(['$(OpenVsroIncludes)'] + includes)
    defs = ';'.join(['$(OpenVsroDefines)'] + defines + ['$(NMakePreprocessorDefinitions)'])

    out = []
    if target:
        comment = ['<!-- %s (%s): "nmake %s" of the repository Makefile, driven from the IDE.'
                   % (name, folder, target),
                   '     ConfigurationType "Makefile" means the IDE never compiles anything itself - it runs',
                   '     build.cmd, which puts the portable VC++ 2005 SP1 toolchain on PATH first.']
    else:
        comment = ['<!-- %s (%s): for navigation and IntelliSense only. Its code has no nmake target of'
                   % (name, folder),
                   '     its own: the exes that use it compile it, so the project is not part of the',
                   '     solution build.']
    comment.append('     Written by tools\\gen_ide_projects.py; run it again after adding or removing files. -->')
    project_header(out, name, comment)

    for cfg, macro, build, _ in CONFIGS:
        cond = "'$(Configuration)|$(Platform)'=='%s|Win32'" % cfg
        exe = '$(RepoRoot)%s\\bin\\%s' % (build, output) if output else ''
        out.append('  <PropertyGroup Condition="%s">' % cond)
        out.append('    <OutDir>$(RepoRoot)%s\\bin\\</OutDir>' % build)
        out.append('    <IntDir>$(RepoRoot)build\\obj\\ide\\$(ProjectName)\\$(Configuration)\\</IntDir>')
        if target:
            out.append('    <NMakeBuildCommandLine>$(OpenVsroBuild) %s%s</NMakeBuildCommandLine>'
                       % (macro, target))
            out.append('    <NMakeReBuildCommandLine>$(OpenVsroBuild) %sclean %s</NMakeReBuildCommandLine>'
                       % (macro, target))
            out.append('    <NMakeCleanCommandLine>$(OpenVsroBuild) %sclean</NMakeCleanCommandLine>' % macro)
        if exe:
            out.append('    <NMakeOutput>%s</NMakeOutput>' % exe)
        out.append('    <NMakePreprocessorDefinitions>%s</NMakePreprocessorDefinitions>' % defs)
        out.append('    <NMakeIncludeSearchPath>%s</NMakeIncludeSearchPath>' % inc)
        if exe.endswith('.exe'):
            out.append('    <LocalDebuggerCommand>%s</LocalDebuggerCommand>' % exe)
            out.append('    <LocalDebuggerWorkingDirectory>$(RepoRoot)%s\\bin</LocalDebuggerWorkingDirectory>'
                       % build)
            out.append('    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>')
        out.append('  </PropertyGroup>')

    project_items(out, found)
    write(os.path.join(IDE, name + '.vcxproj'), '\n'.join(out) + '\n')
    return found


def cert_vcxproj():
    found = items([CERT_ROOT], ('tools/CertificationServer/target/',), rust=True)
    out = []
    comment = ['<!-- %s (%s): the Rust certification / billing server (%s), built with cargo'
               % (CERT_NAME, CERT_FOLDER, CERT_ROOT.replace('/', '\\')),
               '     (cargo has to be on PATH). Written by tools\\gen_ide_projects.py. -->']
    project_header(out, CERT_NAME, comment)
    crate = '$(RepoRoot)%s' % CERT_ROOT.replace('/', '\\')
    for cfg, _, _, profile in CONFIGS:
        cond = "'$(Configuration)|$(Platform)'=='%s|Win32'" % cfg
        flag = ' --release' if profile == 'release' else ''
        exe = '%s\\target\\%s\\CertificationServer.exe' % (crate, profile)
        out.append('  <PropertyGroup Condition="%s">' % cond)
        out.append('    <OutDir>%s\\target\\%s\\</OutDir>' % (crate, profile))
        out.append('    <IntDir>$(RepoRoot)build\\obj\\ide\\$(ProjectName)\\$(Configuration)\\</IntDir>')
        out.append('    <NMakeBuildCommandLine>cargo build%s --manifest-path "%s\\Cargo.toml"'
                   '</NMakeBuildCommandLine>' % (flag, crate))
        out.append('    <NMakeReBuildCommandLine>cargo clean --manifest-path "%s\\Cargo.toml" &amp;&amp; '
                   'cargo build%s --manifest-path "%s\\Cargo.toml"</NMakeReBuildCommandLine>'
                   % (crate, flag, crate))
        out.append('    <NMakeCleanCommandLine>cargo clean --manifest-path "%s\\Cargo.toml"'
                   '</NMakeCleanCommandLine>' % crate)
        out.append('    <NMakeOutput>%s</NMakeOutput>' % exe)
        out.append('    <LocalDebuggerCommand>%s</LocalDebuggerCommand>' % exe)
        out.append('    <LocalDebuggerWorkingDirectory>%s</LocalDebuggerWorkingDirectory>' % crate)
        out.append('    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>')
        out.append('  </PropertyGroup>')
    project_items(out, found)
    write(os.path.join(IDE, CERT_NAME + '.vcxproj'), '\n'.join(out) + '\n')
    return found


def filters(name, found):
    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- The Solution Explorer folders of %s.vcxproj: the source tree, one folder per' % name)
    out.append('     directory. Written by tools\\gen_ide_projects.py. -->')
    out.append('<Project ToolsVersion="4.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <ItemGroup>')
    for folder in folders(found):
        out.append('    <Filter Include="%s">' % folder)
        out.append('      <UniqueIdentifier>%s</UniqueIdentifier>' % guid(name + '/' + folder))
        out.append('    </Filter>')
    out.append('  </ItemGroup>')
    for kind in ('ClCompile', 'ClInclude', 'None'):
        group = [i for i in found if i[0] == kind]
        if not group:
            continue
        out.append('  <ItemGroup>')
        for _, path, folder in group:
            if folder:
                out.append('    <%s Include="%s"><Filter>%s</Filter></%s>' % (kind, path, folder, kind))
            else:
                out.append('    <%s Include="%s" />' % (kind, path))
        out.append('  </ItemGroup>')
    out.append('</Project>')
    write(os.path.join(IDE, name + '.vcxproj.filters'), '\n'.join(out) + '\n')


def props():
    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- Settings every ide\\*.vcxproj shares. The build itself is the repository\'s nmake build:')
    out.append('     these are Makefile ("NMake") projects, so the IDE only runs build.cmd and uses the values')
    out.append('     below for navigation and IntelliSense. Written by tools\\gen_ide_projects.py. -->')
    out.append('<Project ToolsVersion="4.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <PropertyGroup>')
    out.append("    <RepoRoot>$([System.IO.Path]::GetFullPath('$(MSBuildThisFileDirectory)..\\'))</RepoRoot>")
    out.append('    <OpenVsroBuild>"$(RepoRoot)build.cmd"</OpenVsroBuild>')
    out.append('    <!-- CFLAGS of the Makefile, without the code generation switches. -->')
    out.append('    <OpenVsroDefines>%s</OpenVsroDefines>' % DEFINES)
    out.append('    <OpenVsroIncludes>%s</OpenVsroIncludes>' % ';'.join(INCLUDES))
    out.append('  </PropertyGroup>')
    out.append('</Project>')
    write(os.path.join(ROOT, 'ide', 'OpenVSRO.props'), '\n'.join(out) + '\n')


def solution():
    # (solution folder, name, built by the solution build)
    projects = [(p[0], p[1], p[2] is not None) for p in PROJECTS]
    projects.append((CERT_FOLDER, CERT_NAME, True))
    out = []
    out.append('')
    out.append('Microsoft Visual Studio Solution File, Format Version 12.00')
    out.append('# Visual Studio Version 17')
    out.append('VisualStudioVersion = 17.0.31903.59')
    out.append('MinimumVisualStudioVersion = 10.0.40219.1')
    for folder in SOLUTION_FOLDERS:
        out.append('Project("%s") = "%s", "%s", "%s"' % (FOLDER_TYPE, folder, folder, guid(folder)))
        out.append('EndProject')
    # The built projects depend on each other in a chain, so the IDE runs one nmake at a time:
    # several nmake runs at once would compile the shared libraries (BSLib, BSNet,
    # ServerFramework) into the same object files together. nmake itself compiles in parallel
    # (/MP).
    previous = None
    for _, name, built in projects:
        out.append('Project("%s") = "%s", "ide\\%s.vcxproj", "%s"'
                   % (VCXPROJ_TYPE, name, name, guid(name)))
        if built and previous:
            out.append('\tProjectSection(ProjectDependencies) = postProject')
            out.append('\t\t%s = %s' % (guid(previous), guid(previous)))
            out.append('\tEndProjectSection')
        if built:
            previous = name
        out.append('EndProject')
    out.append('Project("%s") = "Solution Items", "Solution Items", "%s"'
               % (FOLDER_TYPE, guid('Solution Items')))
    out.append('\tProjectSection(SolutionItems) = preProject')
    for f in ('Makefile', 'README.md', 'build.cmd', 'tools\\setup.ps1',
              'tools\\gen_ide_projects.py', 'toolchain\\env.cmd'):
        out.append('\t\t%s = %s' % (f, f))
    out.append('\tEndProjectSection')
    out.append('EndProject')
    out.append('Global')
    out.append('\tGlobalSection(SolutionConfigurationPlatforms) = preSolution')
    for cfg in CONFIGS:
        out.append('\t\t%s|Win32 = %s|Win32' % (cfg[0], cfg[0]))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(ProjectConfigurationPlatforms) = postSolution')
    for _, name, built in projects:
        for cfg in CONFIGS:
            out.append('\t\t%s.%s|Win32.ActiveCfg = %s|Win32' % (guid(name), cfg[0], cfg[0]))
            if built:
                out.append('\t\t%s.%s|Win32.Build.0 = %s|Win32' % (guid(name), cfg[0], cfg[0]))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(SolutionProperties) = preSolution')
    out.append('\t\tHideSolutionNode = FALSE')
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(NestedProjects) = preSolution')
    for folder, name, _ in projects:
        out.append('\t\t%s = %s' % (guid(name), guid(folder)))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(ExtensibilityGlobals) = postSolution')
    out.append('\t\tSolutionGuid = %s' % guid('OpenVSRO.sln'))
    out.append('\tEndGlobalSection')
    out.append('EndGlobal')
    write(os.path.join(ROOT, 'OpenVSRO.sln'), '\n'.join(out) + '\n')


def main():
    if not os.path.exists(os.path.join(ROOT, '.git')):
        sys.exit('run this from a checkout: the file lists come from "git ls-files"')
    if not os.path.isdir(IDE):
        os.makedirs(IDE)
    print('writing:')
    props()
    total = 0
    names = []
    for project in PROJECTS:
        found = vcxproj(*project)
        filters(project[1], found)
        total += len(found)
        names.append(project[1])
    found = cert_vcxproj()
    filters(CERT_NAME, found)
    total += len(found)
    names.append(CERT_NAME)
    solution()
    # Project files of earlier layouts.
    for f in os.listdir(IDE):
        base = f.split('.vcxproj')[0]
        if f.endswith(('.vcxproj', '.vcxproj.filters')) and base not in names:
            os.remove(os.path.join(IDE, f))
            print('    removed ide\\' + f)
    print('%d projects in %d solution folders, %d files, %d configurations'
          % (len(names), len(SOLUTION_FOLDERS), total, len(CONFIGS)))


if __name__ == '__main__':
    main()

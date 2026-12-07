r"""Generate OpenVSRO.sln and the ide\*.vcxproj / *.vcxproj.filters files.

    py tools\gen_ide_projects.py

The build itself is always the repository's nmake build: the projects are Makefile ("NMake")
projects, so the IDE runs build.cmd and uses the rest only for navigation and IntelliSense.

Why the file lists are written out instead of using <ClCompile Include="...\**\*.cpp" />:
Visual Studio cannot put wildcard items into folders (Solution Explorer shows one flat list per
project) and warns about them on every load - "Wildcards and/or some other MSBuild constructs
used in project item definitions are not supported by the project editor". Rider resolves them
and shows the tree, which is why the two IDEs looked different. With the files listed and a
matching .vcxproj.filters, both show the same folders and neither warns. Run this script again
after adding or removing source files (or let Visual Studio do it: with real items it can add
and remove files itself).

The folders mirror the source tree, the way Rider lays it out: a file keeps the path it has under
its source root, below a folder named after that root - unless the root holds no files of its own,
in which case its subdirectories are the top level folders (JMX_CommonServers -> AgentServer,
DownloadServer, ...; JMX_ServerFramework -> ServerFramework; Landscape -> MapEngine).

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
    'Libraries':      '{EA230E5C-656C-5FC7-9C3D-9FCEA4A6C523}',
    'Servers':        '{C4B4E15A-20B5-507C-8DA6-01C4E8932533}',
    'GameServer':     '{F468163B-C98B-5772-B728-9AA68ECCB7C7}',
    'GFXFileManager': '{E2D92AE6-5DFE-54A5-9D79-2E140408FB77}',
    'Launcher':       '{DE6BC5CD-C354-5329-BA0A-C0FCB2313983}',
    'Client':         '{47E0E1B5-565B-5F8F-BF29-A433397D83B9}',
    'Solution Items': '{C370682F-627D-5FCC-885A-B82FAC3C2176}',
    'OpenVSRO.sln':   '{14208B11-C63C-5FF7-B490-81930E3DA367}',
}

SOURCES = 'cpp', 'c'
HEADERS = 'h', 'hpp', 'inl'
OTHERS = 'rc', 'def'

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

# name, nmake target, what the target produces (under the bin or lib folder of the build), the
# source roots, extra defines, extra include folders, debuggable.
PROJECTS = [
    ('Libraries', 'all', 'lib/BSLib.lib',
     ['JMX_Library/BSLib', 'JMX_Library/BSNet', 'JMX_Library/EngineCommon',
      'JMX_ServerFramework'], [], [], False),
    ('Servers', 'servers', 'bin/GatewayServer.exe',
     ['JMX_CommonServers', 'SilkroadOnline/Server/SR_ShardManager',
      'SilkroadOnline/Server/ServerCommon'], [], [], True),
    ('GameServer', 'gameserver', 'bin/SR_GameServer.exe',
     ['SilkroadOnline/Server/SR_GameServer', 'SilkroadOnline/Server/ServerCommon',
      'JMX_Library/NavMesh_new'], [], [], True),
    ('GFXFileManager', 'gfxfilemanager', 'bin/GFXFileManager.dll',
     ['JMX_Library/gfx/GFXFileManager'], [], [], False),
    ('Launcher', 'launcher', 'bin/Silkroad.exe',
     ['SilkroadOnline/Client/Launcher', 'Common/Framework', 'JMX_Library/GFXFileManager'],
     ['AUTOFILEMANAGER_LAUNCHER', 'BS_LINKS_MFC'], LAUNCHER_INCLUDES, True),
    ('Client', 'client', 'bin/sro_client.exe',
     ['SilkroadOnline/Client/client', 'SilkroadOnline/Client/Landscape',
      'JMX_Library/EngineCommon'], ['SRO_CLIENT'], CLIENT_INCLUDES, True),
]

# The two configurations: name, the macro build.cmd gets before the target, the build folder.
CONFIGS = [('Release', '', 'build'), ('Debug', 'FAST=1 ', 'build\\fast')]


def guid(name):
    if name in PINNED:
        return PINNED[name]
    return '{%s}' % str(uuid.uuid5(NS, name)).upper()


def tracked(root):
    """Every file git knows about under root, so nothing generated or left over gets in."""
    out = subprocess.check_output(['git', 'ls-files', '-z', '--', root], cwd=ROOT)
    return [p for p in out.decode('utf-8').split('\0') if p]


def classify(path):
    ext = path.rsplit('.', 1)[-1].lower() if '.' in path else ''
    if ext in SOURCES:
        return 'ClCompile'
    if ext in HEADERS:
        return 'ClInclude'
    if ext in OTHERS:
        return 'None'
    return None


def items(roots):
    """[(item kind, path relative to ide\\, folder in Solution Explorer)], sorted.

    A source root that holds no files of its own is not a folder: its subdirectories are the
    top level ones instead (JMX_CommonServers -> AgentServer, DownloadServer, ...;
    JMX_ServerFramework -> ServerFramework; Landscape -> MapEngine). That is how Rider lays
    the tree out, and it keeps the two IDEs showing the same thing.
    """
    found = []
    for root in roots:
        paths = [p for p in tracked(root) if classify(p)]
        below = [p[len(root) + 1:] for p in paths]        # the path below the root
        keep = any('/' not in rest for rest in below)     # files directly in the root
        label = root.rsplit('/', 1)[-1]
        for path, rest in zip(paths, below):
            parts = rest.split('/')[:-1]                  # the directories, without the file
            if keep:
                parts.insert(0, label)
            found.append((classify(path), '..\\' + path.replace('/', '\\'),
                          '\\'.join(parts)))
    return sorted(found, key=lambda i: (i[2].lower(), i[1].lower()))


def folders(found):
    """Every folder of the project and all of its parents, parents first."""
    all_of_them = set()
    for _, _, folder in found:
        parts = folder.split('\\')
        for n in range(1, len(parts) + 1):
            all_of_them.add('\\'.join(parts[:n]))
    return sorted(all_of_them, key=lambda f: (f.count('\\'), f.lower()))


def write(path, text):
    with open(path, 'w', encoding='utf-8-sig', newline='\r\n') as f:
        f.write(text.replace('\r\n', '\n'))
    print('    ' + os.path.relpath(path, ROOT))


def vcxproj(name, target, output, roots, defines, includes, debuggable):
    found = items(roots)
    inc = ';'.join(['$(OpenVsroIncludes)'] + includes)
    defs = ';'.join(['$(OpenVsroDefines)'] + defines + ['$(NMakePreprocessorDefinitions)'])

    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- %s: "nmake %s" of the repository Makefile, driven from the IDE.' % (name, target))
    out.append('     ConfigurationType "Makefile" means the IDE never compiles anything itself - it runs')
    out.append('     build.cmd, which puts the portable VC++ 2005 SP1 toolchain on PATH first.')
    out.append('     Written by tools\\gen_ide_projects.py; run it again after adding or removing files. -->')
    out.append('<Project DefaultTargets="Build" ToolsVersion="15.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <ItemGroup Label="ProjectConfigurations">')
    for cfg, _, _ in CONFIGS:
        out.append('    <ProjectConfiguration Include="%s|Win32">' % cfg)
        out.append('      <Configuration>%s</Configuration>' % cfg)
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

    for cfg, macro, folder in CONFIGS:
        cond = "'$(Configuration)|$(Platform)'=='%s|Win32'" % cfg
        exe = '$(RepoRoot)%s\\%s' % (folder, output.replace('/', '\\'))
        out.append('  <PropertyGroup Condition="%s">' % cond)
        out.append('    <OutDir>$(RepoRoot)%s\\bin\\</OutDir>' % folder)
        out.append('    <IntDir>$(RepoRoot)build\\obj\\ide\\$(ProjectName)\\$(Configuration)\\</IntDir>')
        out.append('    <NMakeBuildCommandLine>$(OpenVsroBuild) %s%s</NMakeBuildCommandLine>' % (macro, target))
        out.append('    <NMakeReBuildCommandLine>$(OpenVsroBuild) %sclean %s</NMakeReBuildCommandLine>'
                   % (macro, target))
        out.append('    <NMakeCleanCommandLine>$(OpenVsroBuild) %sclean</NMakeCleanCommandLine>' % macro)
        out.append('    <NMakeOutput>%s</NMakeOutput>' % exe)
        out.append('    <NMakePreprocessorDefinitions>%s</NMakePreprocessorDefinitions>' % defs)
        out.append('    <NMakeIncludeSearchPath>%s</NMakeIncludeSearchPath>' % inc)
        if debuggable:
            out.append('    <LocalDebuggerCommand>%s</LocalDebuggerCommand>' % exe)
            out.append('    <LocalDebuggerWorkingDirectory>$(RepoRoot)%s\\bin</LocalDebuggerWorkingDirectory>'
                       % folder)
            out.append('    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>')
        out.append('  </PropertyGroup>')

    for kind in ('ClCompile', 'ClInclude', 'None'):
        group = [i for i in found if i[0] == kind]
        if not group:
            continue
        out.append('  <ItemGroup>')
        out.extend('    <%s Include="%s" />' % (kind, path) for _, path, _ in group)
        out.append('  </ItemGroup>')

    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />')
    out.append('</Project>')
    write(os.path.join(IDE, name + '.vcxproj'), '\n'.join(out) + '\n')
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
            out.append('    <%s Include="%s"><Filter>%s</Filter></%s>' % (kind, path, folder, kind))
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
    vcxproj_type = '{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}'
    folder_type = '{2150E333-8FDC-42A3-9474-1A3956D46DE8}'
    out = []
    out.append('')
    out.append('Microsoft Visual Studio Solution File, Format Version 12.00')
    out.append('# Visual Studio Version 17')
    out.append('VisualStudioVersion = 17.0.31903.59')
    out.append('MinimumVisualStudioVersion = 10.0.40219.1')
    for name, _, _, _, _, _, _ in PROJECTS:
        out.append('Project("%s") = "%s", "ide\\%s.vcxproj", "%s"'
                   % (vcxproj_type, name, name, guid(name)))
        out.append('EndProject')
    out.append('Project("%s") = "Solution Items", "Solution Items", "%s"'
               % (folder_type, guid('Solution Items')))
    out.append('\tProjectSection(SolutionItems) = preProject')
    for f in ('Makefile', 'README.md', 'build.cmd', 'tools\\setup.ps1',
              'tools\\gen_ide_projects.py', 'toolchain\\env.cmd'):
        out.append('\t\t%s = %s' % (f, f))
    out.append('\tEndProjectSection')
    out.append('EndProject')
    out.append('Global')
    out.append('\tGlobalSection(SolutionConfigurationPlatforms) = preSolution')
    for cfg, _, _ in CONFIGS:
        out.append('\t\t%s|Win32 = %s|Win32' % (cfg, cfg))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(ProjectConfigurationPlatforms) = postSolution')
    for name, _, _, _, _, _, _ in PROJECTS:
        for cfg, _, _ in CONFIGS:
            out.append('\t\t%s.%s|Win32.ActiveCfg = %s|Win32' % (guid(name), cfg, cfg))
            out.append('\t\t%s.%s|Win32.Build.0 = %s|Win32' % (guid(name), cfg, cfg))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(SolutionProperties) = preSolution')
    out.append('\t\tHideSolutionNode = FALSE')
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
    for project in PROJECTS:
        found = vcxproj(*project)
        filters(project[0], found)
        total += len(found)
    solution()
    print('%d projects, %d files, %d configurations'
          % (len(PROJECTS), total, len(CONFIGS)))


if __name__ == '__main__':
    main()

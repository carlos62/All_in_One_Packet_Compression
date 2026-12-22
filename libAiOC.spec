Name:           libAiOC
Version:        0.1.0
Release:        0
Summary:        Three-Stage Real-Time Network Packet Compression Library
License:        GPL-2.0-only
Group:          System/Libraries
URL:            https://github.com
Source0:        %{name}-%{version}.tar.xz
BuildRequires:  gcc
BuildRequires:  make

%description
AiOC (All-in-One Packet Compression) unifies Protocol-Independent Header
Compression (PIhC), Stateful Paged Unicode Transformation (UTFC), and
Language Interdependent Compression (LIC) into a zero-allocation C11 library.

%package -n libAiOC0
Summary:        Shared runtime library for AiOC packet compression
Group:          System/Libraries

%description -n libAiOC0
Runtime shared library for AiOC (PIhC + UTFC + LIC).

%package devel
Summary:        Development headers and libraries for libAiOC
Group:          Development/Libraries/C and C++
Requires:       libAiOC0 = %{version}

%description devel
Header files and development symlinks for compiling applications (such as
OpenVPN) against libAiOC.

%package -n aioc-tools
Summary:        Command-line test and benchmark tools for AiOC
Group:          Productivity/Networking/Diagnostic

%description -n aioc-tools
Interactive hex-dump test runner and multi-stage statistics tool for AiOC.

%prep
%autosetup

%build
# 1. Standard-Build (kompatibel mit allen CPUs der Zielarchitektur)
make %{?_smp_mflags} OPTFLAGS="%{optflags} -O3 -DNDEBUG"

# 2. Auf x86_64 zusaetzlich die AVX2/BMI2-optimierte x86-64-v3 Variante bauen
%ifarch x86_64
mkdir -p v3_build
gcc -std=c11 -Wall -Wextra -Wpedantic -fno-strict-aliasing \
    %{optflags} -O3 -march=x86-64-v3 -DNDEBUG \
    -fPIC -shared -Wl,-soname,libAiOC.so.0 \
    pihc/pihc.c utfc/utfc.c lic/LIC.c aioc.c \
    -o v3_build/libAiOC.so.0.1.0
%endif

%install
make install DESTDIR=%{buildroot} PREFIX=%{_prefix} LIBDIR=%{_libdir}

%ifarch x86_64
install -d %{buildroot}%{_libdir}/glibc-hwcaps/x86-64-v3
install -m 0755 v3_build/libAiOC.so.0.1.0 %{buildroot}%{_libdir}/glibc-hwcaps/x86-64-v3/libAiOC.so.0.1.0
ln -sf libAiOC.so.0.1.0 %{buildroot}%{_libdir}/glibc-hwcaps/x86-64-v3/libAiOC.so.0
%endif

%post -n libAiOC0 -p /sbin/ldconfig
%postun -n libAiOC0 -p /sbin/ldconfig

%files -n libAiOC0
%license LICENCE.txt
%{_libdir}/libAiOC.so.0*
%ifarch x86_64
%dir %{_libdir}/glibc-hwcaps
%dir %{_libdir}/glibc-hwcaps/x86-64-v3
%{_libdir}/glibc-hwcaps/x86-64-v3/libAiOC.so.0*
%endif

%files devel
%doc README.md README-SECURITY.en.md
%{_includedir}/aioc
%{_libdir}/libAiOC.so

%files -n aioc-tools
%{_bindir}/aioc_test

%changelog
* Tue Dec 22 2026 Hans Carlos Hofmann <carlos@hchs.de> - 0.1.0-0
- Initial OBS package release with x86-64-v3 glibc-hwcaps support

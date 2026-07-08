# Crystal Viewer Build & Deploy

Crystal Viewer의 WebAssembly 빌드와 Next.js 배포 이미지를 생성하기 위한 프로젝트.

## Version

현재 Crystal Viewer 배포 버전은 다음과 같다.

```text
0.0.4
```

Docker 배포 이미지 태그에도 동일한 버전을 사용한다.

```text
crystalviewer-nextjs:0.0.4
```

---

## Dependencies

`dependencies/` 디렉터리는 Git 저장소에 포함하지 않는다.

`dependencies/`에는 VTK, OCCT 등 WASM 빌드에 필요한 외부 빌드 의존성이 포함되어 있으며, 파일 수와 용량이 크기 때문에 Git으로 직접 관리하지 않는다.

WASM 빌드 전에 별도로 제공되는 공유 링크에서 dependencies 압축파일을 내려받아 프로젝트 루트에 해제해야 한다.

### Dependencies 다운로드

공유 링크: 테스트 서버 로그인 필요 (test/test)

[dependencies_emsdk403_0.0.3.zip 다운로드](https://ft-test.edison.re.kr/home/shared/dependencies_emsdk403_0.0.3.zip)





### Dependencies 압축파일 생성

기존 `dependencies/` 디렉터리를 압축파일로 생성한다.

Windows CMD:

```bat
powershell -Command "Compress-Archive -Path dependencies -DestinationPath dependencies_emsdk403_0.0.3.zip -Force"

---

## Project Layout

```text
CrystalViewer_BuildDeploy/
├─ Dockerfile.build
├─ Dockerfile.deploy
├─ build-wasm.bat
├─ build-wasm.sh
├─ CMakeLists.txt
├─ Dependency.cmake
├─ package.json
├─ app/
├─ components/
├─ lib/
├─ types/
├─ src_260706_0.0.4/
├─ src_260617_0.0.3/
├─ dependencies/
├─ resources/
└─ build-wasm-output/
   ├─ vscode/
   └─ web/
```

주요 디렉터리 역할:

```text
src_260706_0.0.4/
  WASM 빌드에 사용할 C++ 소스 코드

dependencies/
  VTK, OCCT, voro++, spglib, imgui 등 WASM 빌드 의존성

resources/
  Emscripten preload-file로 포함할 resource 파일

build-wasm-output/
  WASM 빌드 결과물 저장 위치

app/, components/, lib/, types/
  Next.js 애플리케이션 소스
```

`src_260706_0.0.4`은 기본 소스 폴더명이다. 다른 소스 폴더를 사용하려면 `SRC_DIR` 환경변수를 변경해서 빌드한다.

Linux 예:

```bash
SRC_DIR=src_260701_0.0.4 BUILD_TARGET=web ./build-wasm.sh
```

Windows CMD 예:

```bat
set SRC_DIR=src_260701_0.0.4
set BUILD_TARGET=web
build-wasm.bat
```

---

## Docker Images

이 프로젝트는 두 종류의 Docker 이미지를 사용한다.

```text
1. WASM 빌드 전용 이미지
   - Dockerfile.build
   - image: crystalviewer-wasm-builder:emsdk-4.0.3
   - emsdk 4.0.3, cmake, ninja-build 기반
   - WASM 빌드에만 사용

2. Next.js 배포용 이미지
   - Dockerfile.deploy
   - image: crystalviewer-nextjs:0.0.4
   - Next.js standalone production image
   - build-wasm-output/web 결과물 포함
```

---

## 1. WASM 빌드 전용 이미지 생성

`Dockerfile.build`를 사용해서 WASM 빌드 전용 이미지를 생성한다.

```bash
docker build -t crystalviewer-wasm-builder:emsdk-4.0.3 -f Dockerfile.build .
```

생성되는 이미지:

```text
crystalviewer-wasm-builder:emsdk-4.0.3
```

이 이미지는 WASM 빌드 환경만 포함한다.

```text
emsdk 4.0.3
cmake
ninja-build
git
ca-certificates
```

소스 코드, dependencies, resources는 이미지에 포함하지 않는다. 빌드 시점에 아래와 같이 mount해서 사용한다.

```text
Host                    Container
----                    ---------
./<SRC_DIR>          -> /work/webassembly/src
./dependencies       -> /work/webassembly/dependencies
./resources          -> /work/webassembly/resources
./build-wasm-output  -> /out
```

`<SRC_DIR>`의 기본값은 `src_260706_0.0.4`이다.

---

## 2. WASM Build Target

WASM 빌드는 `BUILD_TARGET` 값에 따라 두 방식으로 수행한다.

| BUILD_TARGET | 용도                                       | CMake 옵션                | Output                      |
| ------------ | ---------------------------------------- | ----------------------- | --------------------------- |
| `vscode`     | VS Code Extension / code-server Webview용 | `-DWB_USE_PTHREADS=OFF` | `build-wasm-output/vscode/` |
| `web`        | Web / Next.js pthreads 빌드용               | `-DWB_USE_PTHREADS=ON`  | `build-wasm-output/web/`    |

빌드 결과물은 다음 구조로 생성된다.

```text
build-wasm-output/
├─ vscode/
│  ├─ VTK-Workbench.js
│  ├─ VTK-Workbench.wasm
│  └─ VTK-Workbench.data
└─ web/
   ├─ VTK-Workbench.js
   ├─ VTK-Workbench.wasm
   └─ VTK-Workbench.data
```

---

## 3. WASM 빌드

WASM 빌드는 `build-wasm.bat` 또는 `build-wasm.sh`를 사용한다.

### Windows: VS Code Extension용 빌드

```bat
set BUILD_TARGET=vscode
set SRC_DIR=src_260706_0.0.4
build-wasm.bat
```

결과물:

```text
build-wasm-output\vscode\
```

### Windows: Web / Next.js용 빌드

```bat
set BUILD_TARGET=web
set SRC_DIR=src_260706_0.0.4
build-wasm.bat
```

결과물:

```text
build-wasm-output\web\
```

### Linux: 실행 권한 부여

```bash
chmod +x build-wasm.sh
```

### Linux: VS Code Extension용 빌드

```bash
BUILD_TARGET=vscode SRC_DIR=src_260706_0.0.4 ./build-wasm.sh
```

결과물:

```text
build-wasm-output/vscode/
```

### Linux: Web / Next.js용 빌드

```bash
BUILD_TARGET=web SRC_DIR=src_260706_0.0.4 ./build-wasm.sh
```

결과물:

```text
build-wasm-output/web/
```

다른 소스 폴더를 사용할 경우 `SRC_DIR`만 변경한다.

```bash
BUILD_TARGET=web SRC_DIR=<소스_폴더명> ./build-wasm.sh
```

Windows CMD:

```bat
set BUILD_TARGET=web
set SRC_DIR=<소스_폴더명>
build-wasm.bat
```

---

## 4. WASM 결과물 사용

빌드 후 필요한 프로젝트 위치로 복사해서 사용한다.

### VS Code Extension

```text
build-wasm-output/vscode/* -> VS Code Extension 프로젝트의 media/
```

복사 대상 예:

```text
CrystalViewer_VSCodeExtension/
└─ media/
   ├─ VTK-Workbench.js
   ├─ VTK-Workbench.wasm
   └─ VTK-Workbench.data
```

### Next.js

Next.js 배포 이미지는 `Dockerfile.deploy`에서 `build-wasm-output/web/`을 직접 복사한다.

```text
build-wasm-output/web/* -> image 내부 /app/public/wasm/
```

따라서 Docker 배포 이미지를 만들 때는 사용자가 별도로 `public/wasm/`에 복사할 필요가 없다.

로컬 Next.js 개발 서버에서 직접 테스트할 때만 아래처럼 복사해서 사용할 수 있다.

Linux:

```bash
mkdir -p public/wasm
cp build-wasm-output/web/VTK-Workbench.js public/wasm/
cp build-wasm-output/web/VTK-Workbench.wasm public/wasm/
cp build-wasm-output/web/VTK-Workbench.data public/wasm/
```

Windows CMD:

```bat
if not exist public\wasm mkdir public\wasm
copy /Y build-wasm-output\web\VTK-Workbench.js public\wasm\
copy /Y build-wasm-output\web\VTK-Workbench.wasm public\wasm\
copy /Y build-wasm-output\web\VTK-Workbench.data public\wasm\
```

---

## 5. Next.js 배포용 이미지 생성

Next.js 배포용 이미지는 `Dockerfile.deploy`를 사용해서 생성한다.

전제 조건:

```text
build-wasm-output/web/
├─ VTK-Workbench.js
├─ VTK-Workbench.wasm
└─ VTK-Workbench.data
```

이미지 빌드:

```bash
docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
```

빌드 로그를 자세히 보고 싶으면 다음 옵션을 사용한다.

```bash
docker build --no-cache --progress=plain -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
```

생성되는 이미지:

```text
crystalviewer-nextjs:0.0.4
```

---

## 6. Next.js 배포 컨테이너 실행

```bash
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

접속:

```text
http://localhost:3000
```

`/` 경로는 `/workbench`로 redirect된다.

직접 접속:

```text
http://localhost:3000/workbench
```

컨테이너 로그 확인:

```bash
docker logs -f crystalviewer-test
```

컨테이너 종료:

```bash
docker stop crystalviewer-test
```

`--rm` 옵션을 사용했기 때문에 종료 후 컨테이너는 자동 삭제된다.

---

## 7. WASM 파일 제공 확인

컨테이너 실행 후 아래 URL이 정상 응답해야 한다.

```text
http://localhost:3000/wasm/VTK-Workbench.js
http://localhost:3000/wasm/VTK-Workbench.wasm
http://localhost:3000/wasm/VTK-Workbench.data
```

curl 확인:

```bash
curl -I http://localhost:3000/wasm/VTK-Workbench.js
curl -I http://localhost:3000/wasm/VTK-Workbench.wasm
curl -I http://localhost:3000/wasm/VTK-Workbench.data
```

정상 응답 예:

```text
HTTP/1.1 200 OK
```

브라우저 개발자도구 Console에서 다음 로그가 보이면 WASM 초기화가 정상적으로 진행된 것이다.

```text
VtkModule runtime initialized.
VtkModule instance initialized.
```

---

## 8. Liferay 연동 테스트

Workbench는 부모 창 또는 opener와 `postMessage` 방식으로 XSF 데이터를 주고받는다.

Workbench 쪽에서는 다음 메시지를 부모 또는 opener에 요청한다.

```text
{ type: "request_xsf" }
```

부모 페이지 또는 Liferay 페이지는 다음 형식 중 하나로 데이터를 전달할 수 있다.

### URL 전달

```javascript
iframe.contentWindow.postMessage({
  url: "https://example.com/path/structure.xsf",
  fileName: "structure.xsf"
}, "*");
```

### XSF 텍스트 직접 전달

```javascript
iframe.contentWindow.postMessage({
  type: "integrate_xsf_text",
  fileName: "structure.xsf",
  text: "XSF file content..."
}, "*");
```

### ArrayBuffer 전달

```javascript
iframe.contentWindow.postMessage({
  fileName: "structure.xsf",
  arrayBuffer: buffer
}, "*");
```

수신된 데이터는 WASM FS에 적재된 후 `handleStructureFile()` 또는 `loadArrayBuffer()`를 통해 로딩된다.

---

## 9. 전체 작업 순서

### VS Code Extension용 WASM 생성

Linux:

```bash
docker build -t crystalviewer-wasm-builder:emsdk-4.0.3 -f Dockerfile.build .
BUILD_TARGET=vscode SRC_DIR=src_260706_0.0.4 ./build-wasm.sh
```

Windows CMD:

```bat
docker build -t crystalviewer-wasm-builder:emsdk-4.0.3 -f Dockerfile.build .

set BUILD_TARGET=vscode
set SRC_DIR=src_260706_0.0.4
build-wasm.bat
```

다른 소스 폴더를 사용할 경우:

```bash
BUILD_TARGET=vscode SRC_DIR=<소스_폴더명> ./build-wasm.sh
```

Windows CMD:

```bat
set BUILD_TARGET=vscode
set SRC_DIR=<소스_폴더명>
build-wasm.bat
```

결과물:

```text
build-wasm-output/vscode/
```

이후 VS Code Extension 프로젝트의 `media/`로 복사한다.

---

### Web / Next.js 배포 이미지 생성

Linux:

```bash
docker build -t crystalviewer-wasm-builder:emsdk-4.0.3 -f Dockerfile.build .
BUILD_TARGET=web SRC_DIR=src_260706_0.0.4 ./build-wasm.sh

docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

Windows CMD:

```bat
docker build -t crystalviewer-wasm-builder:emsdk-4.0.3 -f Dockerfile.build .

set BUILD_TARGET=web
set SRC_DIR=src_260706_0.0.4
build-wasm.bat

docker build -t crystalviewer-nextjs:0.0.4 -f Dockerfile.deploy .
docker run --rm -p 3000:3000 --name crystalviewer-test crystalviewer-nextjs:0.0.4
```

다른 소스 폴더를 사용할 경우:

```bash
BUILD_TARGET=web SRC_DIR=<소스_폴더명> ./build-wasm.sh
```

Windows CMD:

```bat
set BUILD_TARGET=web
set SRC_DIR=<소스_폴더명>
build-wasm.bat
```

접속:

```text
http://localhost:3000/
```
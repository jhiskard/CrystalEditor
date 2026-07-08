"use client";

type VtkWasmModule = {
  integrateXSF?: (fileName: string) => void;
};

type WindowWithVtk = Window & {
  VtkModule?: VtkWasmModule;
};

export default function LiferayIntegrateButton() {
  const handleIntegrate = () => {
    const vm = (window as WindowWithVtk).VtkModule;

    if (vm && typeof vm.integrateXSF === "function") {
      console.log("[React] Liferay 연동 요청 시작...");

      try {
        vm.integrateXSF("structure.xsf");
      } catch (e) {
        console.error("C++ 함수 실행 실패:", e);
        alert("연동 중 오류가 발생했습니다.");
      }
    } else {
      console.warn("VtkModule이 준비되지 않았거나 integrateXSF 함수가 없습니다.");
      alert("엔진 로딩 중입니다. 잠시 후 시도해주세요.");
    }
  };

  return (
    <button
      type="button"
      onClick={handleIntegrate}
      className="rounded-md border border-gray-300 bg-white px-3 py-2 text-sm text-gray-900 shadow-sm hover:bg-gray-50"
    >
      Liferay 연동
    </button>
  );
}
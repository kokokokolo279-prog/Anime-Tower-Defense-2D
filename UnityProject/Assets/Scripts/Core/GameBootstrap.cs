using UnityEngine;

namespace AnimeTowerDefense
{
    /// <summary>Entry point for the Unity edition. Keeps global game services alive between scenes.</summary>
    [DefaultExecutionOrder(-1000)]
    public sealed class GameBootstrap : MonoBehaviour
    {
        private static GameBootstrap instance;

        public static GameBootstrap Instance => instance;

        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.BeforeSceneLoad)]
        private static void CreateBootstrap()
        {
            if (instance != null) return;

            var existing = FindFirstObjectByType<GameBootstrap>();
            if (existing != null)
            {
                instance = existing;
                return;
            }

            var root = new GameObject("GameBootstrap");
            root.AddComponent<GameBootstrap>();
        }

        private void Awake()
        {
            if (instance != null && instance != this)
            {
                Destroy(gameObject);
                return;
            }

            instance = this;
            DontDestroyOnLoad(gameObject);
            Application.targetFrameRate = 120;
            QualitySettings.vSyncCount = 1;
            if (GetComponent<GameRuntime>() == null) gameObject.AddComponent<GameRuntime>();
        }
    }
}

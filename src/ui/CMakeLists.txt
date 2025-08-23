target_sources(GitMosaic PRIVATE
        palette.hpp
        palette.cpp

        MainWindow/MainWindow.cpp
        MainWindow/MainWindow.hpp
        MainWindow/MainWindow.ui
        MainWindow/CloneDialog.ui
        MainWindow/CredentialsDialog.ui

        GitViewWindow/GitViewWindow.hpp
        GitViewWindow/GitViewWindow.cpp
        GitViewWindow/GitViewWindow.ui
        GitViewWindow/CommitDialog.ui
        GitViewWindow/BranchDialog.ui
        SettingsDialog/SettingsDialog.cpp
        SettingsDialog/SettingsDialog.hpp
        SettingsDialog/SettingsDialog.ui

        GitTreeScene/GitTreeScene.cpp
        GitTreeScene/GitTreeScene.hpp
        GitTreeScene/GitTreeNode.cpp
        GitTreeScene/GitTreeNode.hpp
        GitTreeScene/GitTreeLine.cpp
        GitTreeScene/GitTreeLine.hpp
        GitTreeScene/GitTreeBranch.cpp
        GitTreeScene/GitTreeBranch.hpp
        GitTreeScene/GitTreeLabel.cpp
        GitTreeScene/GitTreeLabel.hpp
        GitTreeScene/AmendDialog.ui
        GitTreeScene/RevertDialog.ui
)

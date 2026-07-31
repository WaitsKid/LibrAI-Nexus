cmake_minimum_required(VERSION 3.16)

project(LibrAI_Nexus VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(QT_QML_GENERATE_QMLLS_INI ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Sql QuickControls2 Network WebSockets Charts Widgets)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appLibrAI_Nexus
        main.cpp
)

qt_add_qml_module(appLibrAI_Nexus
        URI LibrAI_Nexus
        QML_FILES
        Main.qml
        Components/AppButton.qml
        Components/AppTextField.qml
        Components/PasswordField.qml
        Components/CheckBoxRow.qml
        Components/StatusBadge.qml
        Components/ToastMessage.qml
        Components/SidebarItem.qml
        Components/StatCard.qml
        Components/BookPreviewCard.qml
        Components/DatabaseSettingsDialog.qml
        Components/AppComboBox.qml
        Components/BookCard.qml
        Components/BookDetailDrawer.qml
        Components/ReservationCard.qml
        Components/AdminReservationCard.qml
        Components/CartItemCard.qml
        Components/OrderCard.qml
        Components/BorrowRecordCard.qml
        Components/BorrowAuditCard.qml
        Components/AdminBorrowRecordCard.qml
        Components/ConfirmActionPopup.qml
        Components/BookEditorPopup.qml
        Components/StockAdjustPopup.qml
        Components/CategoryEditorPopup.qml
        Components/AdminBookCard.qml
        Components/CategoryManageCard.qml
        Components/AdminUserCard.qml
        Components/AdminReaderDetailDrawer.qml
        Components/UserEditorPopup.qml
        Components/UserStatusPopup.qml
        Components/CreditAdjustPopup.qml
        Components/MembershipEditorPopup.qml
        Components/AiMessageBubble.qml
        Components/CommunityPostEditorDialog.qml
        Components/CommunityPostCard.qml
        Components/CommunityCommentDrawer.qml
        Components/ModerationDialog.qml
        Components/NotificationCard.qml
        Components/ProfileEditDialog.qml
        Components/PasswordChangeDialog.qml
        Pages/Auth/AuthFlow.qml
        Pages/Auth/LoginPage.qml
        Pages/Auth/RegisterPage.qml
        Pages/Common/AppShell.qml
        Pages/Common/PlaceholderPage.qml
        Pages/Common/SystemSettingsPage.qml
        Pages/Common/AiAgentPage.qml
        Pages/Reader/ReaderHomePage.qml
        Pages/Reader/BookCenterPage.qml
        Pages/Reader/MyLibraryPage.qml
        Pages/Reader/ReservationPage.qml
        Pages/Reader/ShoppingCartPage.qml
        Pages/Reader/MyOrdersPage.qml
        Pages/Reader/MyBorrowsPage.qml
        Pages/Reader/CommunityPage.qml
        Pages/Reader/NotificationPage.qml
        Pages/Reader/ProfilePage.qml
        Pages/Admin/AdminOverviewPage.qml
        Pages/Admin/BorrowAuditPage.qml
        Pages/Admin/ReservationManagementPage.qml
        Pages/Admin/BorrowRecordsPage.qml
        Pages/Admin/BookManagementPage.qml
        Pages/Admin/CategoryManagementPage.qml
        Pages/Admin/UserManagementPage.qml
        Pages/Admin/CommunityManagementPage.qml
        Pages/Admin/DataStatisticsPage.qml
        SOURCES
        Interface/DatabaseManager.h
        Interface/DatabaseManager.cpp
        Interface/AuthService.h
        Interface/AuthService.cpp
        Interface/EmailVerificationService.h
        Interface/EmailVerificationService.cpp
        Interface/SessionManager.h
        Interface/SessionManager.cpp
        Interface/SettingsManager.h
        Interface/SettingsManager.cpp
        Interface/BookService.h
        Interface/BookService.cpp
        Interface/LibraryService.h
        Interface/LibraryService.cpp
        Interface/ReservationService.h
        Interface/ReservationService.cpp
        Interface/ShopService.h
        Interface/ShopService.cpp
        Interface/BorrowService.h
        Interface/BorrowService.cpp
        Interface/AdminCatalogService.h
        Interface/AdminCatalogService.cpp
        Interface/AdminUserService.h
        Interface/AdminUserService.cpp
        Interface/AdminReaderDetailService.h
        Interface/AdminReaderDetailService.cpp
        Interface/DashboardService.h
        Interface/DashboardService.cpp
        Interface/DataStatisticsService.h
        Interface/DataStatisticsService.cpp
        Interface/CommunityService.h
        Interface/CommunityService.cpp
        Interface/NotificationService.h
        Interface/NotificationService.cpp
        Interface/ProfileService.h
        Interface/ProfileService.cpp
        Interface/AiAgentService.h
        Interface/AiAgentService.cpp
        Models/BookListModel.h
        Models/BookListModel.cpp
        Models/BorrowListModel.h
        Models/BorrowListModel.cpp
        Models/AdminBookListModel.h
        Models/AdminBookListModel.cpp
        Models/CategoryListModel.h
        Models/CategoryListModel.cpp
        Models/AdminUserListModel.h
        Models/AdminUserListModel.cpp
        Models/CommunityPostListModel.h
        Models/CommunityPostListModel.cpp
        Models/CommunityCommentListModel.h
        Models/CommunityCommentListModel.cpp
        Models/NotificationListModel.h
        Models/NotificationListModel.cpp
        Models/AiMessageModel.h
        Models/AiMessageModel.cpp
        RESOURCES
        resource.qrc
)
target_include_directories(appLibrAI_Nexus PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Interface
        ${CMAKE_CURRENT_SOURCE_DIR}/Models
)

# 本地开发时优先读取工程目录中的 Config 配置，便于在 Qt Creator 中调试。
target_compile_definitions(appLibrAI_Nexus PRIVATE
        LIBRAI_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

set_target_properties(appLibrAI_Nexus PROPERTIES
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
        MACOSX_BUNDLE TRUE
        WIN32_EXECUTABLE TRUE
)

target_link_libraries(appLibrAI_Nexus
        PRIVATE Qt6::Quick
        Qt6::Sql
        Qt6::QuickControls2
        Qt6::Network
        Qt6::WebSockets
        Qt6::Charts
        Qt6::Widgets
)

install(TARGETS appLibrAI_Nexus
        BUNDLE DESTINATION .
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

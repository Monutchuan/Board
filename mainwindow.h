#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QAction>
#include <QToolBar>
#include <QGraphicsView>
#include <QColor>
#include <QGraphicsPathItem>
#include <QPainterPath>

// 白板视图类，负责处理绘制、擦除、选择和移动操作
class WhiteBoardView : public QGraphicsView {
    Q_OBJECT
public:
    enum ToolMode { SelectMode, MoveMode, DrawMode, EraseMode };

    explicit WhiteBoardView(QWidget *parent = nullptr);

    void setToolMode(ToolMode mode);
    void setDrawColor(const QColor &color);
    void setDrawThickness(int thickness);
    // 简单示例：撤销与复原仅打印信息
    void undo();
    void redo();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    ToolMode m_currentTool;
    bool m_drawing;
    QPoint m_startPos;
    QPainterPath m_currentPath;
    QGraphicsPathItem *m_tempPathItem;   // 用于绘制时的临时路径
    QColor m_drawColor;                  // 绘制笔颜色
    int m_drawThickness;                 // 绘制笔粗细
};

//////////////////////////////////////////////////////////////////////////
// MainWindow 主窗口类，包含工具栏和白板视图
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    // 上部工具栏动作
    void onActMenu();
    void onActDesktop();
    void onActClose();
    // 下部工具栏动作
    void onActSelect();
    void onActMove();
    void onActDraw();
    void onActErase();
    void onActUndo();
    void onActRedo();

private:
    void createActions();
    void createToolBar();

    WhiteBoardView *m_view;
    QToolBar *m_toolBar;

    // 上部工具栏动作
    QAction *actMenu;
    QAction *actDesktop;
    QAction *actClose;
    // 下部工具栏动作
    QAction *actSelect;
    QAction *actMove;
    QAction *actDraw;
    QAction *actErase;
    QAction *actUndo;
    QAction *actRedo;
};

#endif // MAINWINDOW_H

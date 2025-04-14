#include "MainWindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolBar>
#include <QToolButton>
#include <QFileDialog>
#include <QPainter>
#include <QColorDialog>
#include <QDebug>
#include <QMouseEvent>
#include <QApplication>
#include <QScreen>
#include <QActionGroup>
#include <QLabel>
#include <QInputDialog>

//====================== WhiteBoardView 实现 ======================

WhiteBoardView::WhiteBoardView(QWidget *parent)
    : QGraphicsView(parent),
    m_currentTool(DrawMode),   // 默认处于绘制模式
    m_drawing(false),
    m_tempPathItem(nullptr),
    m_drawColor(Qt::white),    // 笔色为白色
    m_drawThickness(2)
{
    setScene(new QGraphicsScene(this));
    // 背景设置为暗绿色
    scene()->setBackgroundBrush(QColor(0, 100, 0));
    setMouseTracking(true);
    // 默认禁用拖拽，依赖工具模式进行切换
    setDragMode(QGraphicsView::NoDrag);
}

void WhiteBoardView::setToolMode(ToolMode mode)
{
    m_currentTool = mode;
    // 根据不同模式，切换视图内置拖拽效果
    switch(m_currentTool) {
    case SelectMode:
        setDragMode(QGraphicsView::RubberBandDrag);
        break;
    case MoveMode:
        setDragMode(QGraphicsView::ScrollHandDrag);
        break;
    case DrawMode:
    case EraseMode:
        setDragMode(QGraphicsView::NoDrag);
        break;
    }
}

void WhiteBoardView::setDrawColor(const QColor &color)
{
    m_drawColor = color;
}

void WhiteBoardView::setDrawThickness(int thickness)
{
    m_drawThickness = thickness;
}

void WhiteBoardView::undo()
{
    // 示例：撤销操作
    qDebug() << "执行撤销操作";
}

void WhiteBoardView::redo()
{
    // 示例：复原操作
    qDebug() << "执行复原操作";
}

void WhiteBoardView::mousePressEvent(QMouseEvent *event)
{
    // 在绘制或擦除模式下，自行处理鼠标事件，其它模式调用默认处理
    if(m_currentTool == DrawMode) {
        m_drawing = true;
        m_currentPath = QPainterPath(mapToScene(event->pos()));
        m_tempPathItem = new QGraphicsPathItem;
        QPen pen(m_drawColor, m_drawThickness, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        m_tempPathItem->setPen(pen);
        scene()->addItem(m_tempPathItem);
    } else if(m_currentTool == EraseMode) {
        m_drawing = true;
        m_currentPath = QPainterPath(mapToScene(event->pos()));
        // 可增加擦除时的视觉效果，此处略
    }
    QGraphicsView::mousePressEvent(event);
}

void WhiteBoardView::mouseMoveEvent(QMouseEvent *event)
{
    if(m_drawing && (m_currentTool == DrawMode || m_currentTool == EraseMode)) {
        m_currentPath.lineTo(mapToScene(event->pos()));
        if(m_tempPathItem)
            m_tempPathItem->setPath(m_currentPath);
        // 如果是擦除模式，可以检测路径与 item 的交集并删除
        if(m_currentTool == EraseMode) {
            QList<QGraphicsItem*> itemsUnder = scene()->items(m_currentPath.boundingRect(), Qt::IntersectsItemShape);
            for(QGraphicsItem *item : itemsUnder) {
                // 此处简单示例，将所有 item 删除，实际应用中可改为局部擦除
                scene()->removeItem(item);
                delete item;
            }
        }
    }
    QGraphicsView::mouseMoveEvent(event);
}

void WhiteBoardView::mouseReleaseEvent(QMouseEvent *event)
{
    if(m_drawing && (m_currentTool == DrawMode || m_currentTool == EraseMode)) {
        m_drawing = false;
        m_tempPathItem = nullptr;  // 绘制项保持在场景中
    }
    QGraphicsView::mouseReleaseEvent(event);
}

//====================== MainWindow 实现 ======================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 创建白板视图作为中央窗口部件
    m_view = new WhiteBoardView(this);
    setCentralWidget(m_view);

    // 创建工具栏及动作
    createActions();
    createToolBar();

    // 默认全屏启动
    showFullScreen();
    setWindowTitle(tr("Qt 白板应用（简化版）"));
}

void MainWindow::createActions()
{
    // 上部工具栏动作
    actMenu = new QAction(QIcon(":/icons/menu.png"), tr("菜单"), this);
    actDesktop = new QAction(QIcon(":/icons/desktop.png"), tr("桌面"), this);
    actClose = new QAction(QIcon(":/icons/close.png"), tr("关闭"), this);

    // 下部工具栏动作（采用互斥复选：选择、移动、绘制、擦除）
    QAction *actSelectLocal = new QAction(QIcon(":/icons/select.png"), tr("选择"), this);
    actSelectLocal->setCheckable(true);
    actSelect = actSelectLocal;
    QAction *actMoveLocal = new QAction(QIcon(":/icons/move.png"), tr("移动"), this);
    actMoveLocal->setCheckable(true);
    actMove = actMoveLocal;
    QAction *actDrawLocal = new QAction(QIcon(":/icons/draw.png"), tr("绘制"), this);
    actDrawLocal->setCheckable(true);
    actDraw = actDrawLocal;
    QAction *actEraseLocal = new QAction(QIcon(":/icons/erase.png"), tr("擦除"), this);
    actEraseLocal->setCheckable(true);
    actErase = actEraseLocal;

    // 设置互斥不可取消（必须有一个一直选中）
    QActionGroup *toolGroup = new QActionGroup(this);
    toolGroup->setExclusive(true);
    toolGroup->addAction(actSelect);
    toolGroup->addAction(actMove);
    toolGroup->addAction(actDraw);
    toolGroup->addAction(actErase);
    // 默认激活绘制模式
    actDraw->setChecked(true);

    // 下部其它动作
    actUndo = new QAction(QIcon(":/icons/undo.png"), tr("撤销"), this);
    actRedo = new QAction(QIcon(":/icons/redo.png"), tr("复原"), this);

    // 连接动作信号槽
    connect(actMenu, &QAction::triggered, this, &MainWindow::onActMenu);
    connect(actDesktop, &QAction::triggered, this, &MainWindow::onActDesktop);
    connect(actClose, &QAction::triggered, this, &MainWindow::onActClose);

    connect(actSelect, &QAction::triggered, this, &MainWindow::onActSelect);
    connect(actMove, &QAction::triggered, this, &MainWindow::onActMove);
    connect(actDraw, &QAction::triggered, this, &MainWindow::onActDraw);
    connect(actErase, &QAction::triggered, this, &MainWindow::onActErase);

    connect(actUndo, &QAction::triggered, this, &MainWindow::onActUndo);
    connect(actRedo, &QAction::triggered, this, &MainWindow::onActRedo);
}

void MainWindow::createToolBar()
{
    m_toolBar = addToolBar(tr("工具栏"));
    m_toolBar->setMovable(false);
    m_toolBar->setFloatable(false);

    // 使用 spacer 实现工具栏内容居中
    QWidget *spacerLeft = new QWidget(this);
    spacerLeft->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(spacerLeft);

    // 添加上部动作：菜单、桌面、关闭
    m_toolBar->addAction(actMenu);
    m_toolBar->addAction(actDesktop);
    m_toolBar->addAction(actClose);

    // 分隔符
    m_toolBar->addSeparator();

    // 添加下部动作：选择、移动、绘制、擦除、撤销、复原
    m_toolBar->addAction(actSelect);
    m_toolBar->addAction(actMove);
    m_toolBar->addAction(actDraw);
    m_toolBar->addAction(actErase);
    m_toolBar->addAction(actUndo);
    m_toolBar->addAction(actRedo);

    QWidget *spacerRight = new QWidget(this);
    spacerRight->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(spacerRight);
}

// 以下各槽函数仅为示例，根据实际需求完善逻辑

void MainWindow::onActMenu()
{
    qDebug() << "菜单被点击";
}

void MainWindow::onActDesktop()
{
    qDebug() << "桌面被点击";
}

void MainWindow::onActClose()
{
    close();
}

void MainWindow::onActSelect()
{
    m_view->setToolMode(WhiteBoardView::SelectMode);
    qDebug() << "切换到选择模式";
}

void MainWindow::onActMove()
{
    m_view->setToolMode(WhiteBoardView::MoveMode);
    qDebug() << "切换到移动模式";
}

void MainWindow::onActDraw()
{
    m_view->setToolMode(WhiteBoardView::DrawMode);
    qDebug() << "切换到绘制模式";
}

void MainWindow::onActErase()
{
    m_view->setToolMode(WhiteBoardView::EraseMode);
    qDebug() << "切换到擦除模式";
}

void MainWindow::onActUndo()
{
    m_view->undo();
}

void MainWindow::onActRedo()
{
    m_view->redo();
}

